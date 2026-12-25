#include "PCH.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#endif

#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

#include "Memory/RhiRecordingResourceSnapshot.h"
#include "Core/Public/Strings/StringUtils.h"

#include <D3D12MemAlloc.h>

#include <algorithm>
#include <cstring>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12MemoryLogger, "RHI.D3D12.Memory");

static D3D12_HEAP_TYPE ToHeapType(RhiMemoryResidencyClass residencyClass) noexcept
{
	switch (residencyClass)
	{
		case RhiMemoryResidencyClass::HostUpload:
			return D3D12_HEAP_TYPE_UPLOAD;
		case RhiMemoryResidencyClass::HostReadback:
			return D3D12_HEAP_TYPE_READBACK;
		case RhiMemoryResidencyClass::DeviceLocal:
		default:
			return D3D12_HEAP_TYPE_DEFAULT;
	}
}

static D3D12_HEAP_FLAGS ToTransientHeapFlags(RhiTransientAllocationPool pool) noexcept
{
	switch (pool)
	{
		case RhiTransientAllocationPool::Buffer:
			return D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS;
		case RhiTransientAllocationPool::Texture:
			return D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES;
		case RhiTransientAllocationPool::RenderTargetTexture:
		case RhiTransientAllocationPool::DepthStencilTexture:
		default:
			return D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES;
	}
}

D3D12GpuMemoryAllocator::D3D12GpuMemoryAllocator(IDXGIAdapter* adapter, ID3D12Device* device) noexcept
{
	const D3D12MA::ALLOCATOR_DESC allocatorDesc{.Flags = D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS, .pDevice = device, .pAdapter = adapter};
	CHECK_D3D12(D3D12MA::CreateAllocator(&allocatorDesc, m_allocator.ReleaseAndGetAddressOf()));
}

D3D12GpuMemoryAllocator::~D3D12GpuMemoryAllocator() noexcept = default;

void D3D12GpuMemoryAllocator::SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept
{
	m_owner.AssertAccess();
	m_allocator->SetCurrentFrameIndex(frameIndex);
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateInitializedUploadBuffer(
	std::span<const std::byte> bytes,
	std::wstring_view debugName,
	std::uint64_t alignment,
	HRESULT* mapStatus) noexcept
{
	if (bytes.empty())
	{
		return {};
	}

	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(bytes.size(), D3D12_RESOURCE_FLAG_NONE, alignment);
	auto allocation = CreateResource(desc, D3D12_RESOURCE_STATE_GENERIC_READ, RhiMemoryResidencyClass::HostUpload, debugName);
	if (!allocation)
	{
		return {};
	}

	void* mapping = nullptr;
	const D3D12_RANGE readRange{0, 0};
	const auto result = allocation->Resource->Map(0, &readRange, &mapping);
	const HRESULT status = SUCCEEDED(result) && !mapping ? E_POINTER : result;
	if (mapStatus)
	{
		*mapStatus = status;
	}
	if (FAILED(status))
	{
		return {};
	}
	std::memcpy(mapping, bytes.data(), bytes.size());
	const D3D12_RANGE writtenRange{0, bytes.size()};
	allocation->Resource->Unmap(0, &writtenRange);
	return allocation;
}

std::unique_ptr<D3D12GpuMemoryBlockRecord> D3D12GpuMemoryAllocator::CreateTransientMemoryBlock(
	RhiTransientAllocationPool pool,
	std::uint64_t sizeInBytes,
	std::uint64_t alignment,
	std::wstring_view debugName) noexcept
{
	m_owner.AssertAccess();
	const D3D12MA::ALLOCATION_DESC allocationDesc{.HeapType = D3D12_HEAP_TYPE_DEFAULT, .ExtraHeapFlags = ToTransientHeapFlags(pool)};
	const D3D12_RESOURCE_ALLOCATION_INFO allocationInfo{.SizeInBytes = sizeInBytes, .Alignment = alignment};
	auto record = std::make_unique<D3D12GpuMemoryBlockRecord>();
	const HRESULT hr = m_allocator->AllocateMemory(&allocationDesc, &allocationInfo, record->Allocation.ReleaseAndGetAddressOf());
	if (FAILED(hr) || record->Allocation->GetHeap() == nullptr)
	{
		return {};
	}

	// The heap can be a block shared with other allocations, so only the allocation takes the name.
	const std::wstring name(debugName);
	record->Allocation->SetName(name.c_str());
	return record;
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateResource(
	const D3D12_RESOURCE_DESC& resourceDesc,
	D3D12_RESOURCE_STATES initialState,
	RhiMemoryResidencyClass residencyClass,
	std::wstring_view debugName,
	bool bRecordingSlotOwned) noexcept
{
	auto record = std::make_unique<D3D12GpuAllocationRecord>();
	record->bRecordingSlotOwned = bRecordingSlotOwned;
	const D3D12MA::ALLOCATION_DESC allocationDesc{.HeapType = ToHeapType(residencyClass)};
	auto** allocation = record->Allocation.ReleaseAndGetAddressOf();
	const HRESULT hr = m_allocator->CreateResource(&allocationDesc, &resourceDesc, initialState, nullptr, allocation, IID_PPV_ARGS(record->Resource.ReleaseAndGetAddressOf()));
	if (FAILED(hr))
	{
		SPDLOG_LOGGER_WARN(
			g_d3d12MemoryLogger,
			"D3D12 allocation failed: hr=0x{:08X} bytes={} heapType={} name='{}'",
			static_cast<std::uint32_t>(hr),
			static_cast<std::uint64_t>(resourceDesc.Width),
			static_cast<int>(allocationDesc.HeapType),
			Strings::ToNarrow(debugName));
		return {};
	}

	record = RegisterResource(std::move(record), debugName);
	record->Allocation->SetName(record->DebugName.c_str());
	return record;
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateAliasingResource(
	D3D12GpuMemoryBlockRecord& heap,
	std::uint64_t heapOffset,
	const D3D12_RESOURCE_DESC& resourceDesc,
	D3D12_RESOURCE_STATES initialState,
	const D3D12_CLEAR_VALUE* optimizedClearValue,
	std::wstring_view debugName) noexcept
{
	auto record = std::make_unique<D3D12GpuAllocationRecord>();
	auto* const allocation = heap.Allocation.Get();
	const HRESULT hr = m_allocator->CreateAliasingResource(allocation, heapOffset, &resourceDesc, initialState, optimizedClearValue, IID_PPV_ARGS(record->Resource.ReleaseAndGetAddressOf()));
	if (FAILED(hr))
	{
		return {};
	}

	record->Allocation = heap.Allocation;
	record->ParentMemoryBlock = &heap;
	record->RecordingLifetime.SetParent(heap.RecordingLifetime);
	++heap.AliasingResourceCount;
	return RegisterResource(std::move(record), debugName);
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::RegisterResource(std::unique_ptr<D3D12GpuAllocationRecord> record, std::wstring_view debugName) noexcept
{
	if (!record->bRecordingSlotOwned)
	{
		m_owner.AssertAccess();
	}
	record->Owner = this;
	record->DebugName = debugName;
	record->Resource->SetName(record->DebugName.c_str());

	std::scoped_lock lock(m_recordsMutex);
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	D3D12GpuCrash::Resource(record->Resource.Get());
	#endif
	m_liveRecords.push_back(record.get());
	return record;
}

void D3D12GpuMemoryAllocator::UnregisterAllocationRecord(D3D12GpuAllocationRecord& record) noexcept
{
	if (!record.bRecordingSlotOwned)
	{
		m_owner.AssertAccess();
	}
	std::scoped_lock lock(m_recordsMutex);
	std::erase(m_liveRecords, &record);
}

void D3D12GpuMemoryAllocator::PublishRecordingReadView() noexcept
{
	m_owner.AssertAccess();
	std::scoped_lock lock(m_recordsMutex);
	auto snapshot = std::make_shared<RhiRecordingResourceSnapshot>(m_liveRecords.size());
	for (D3D12GpuAllocationRecord* record : m_liveRecords)
	{
		if (record->IsExposed())
		{
			snapshot->Add(RhiResourceHandle{record->Resource.Get()}, record->RecordingLifetime);
		}
	}
	snapshot->SortByHandle();
	m_recordingResources.store(std::move(snapshot), std::memory_order_release);
}

void D3D12GpuMemoryAllocator::ClearRecordingReadView() noexcept
{
	m_owner.AssertAccess();
	m_recordingResources.store(nullptr, std::memory_order_release);
}

RhiRecordingResourceLifetime* D3D12GpuMemoryAllocator::RetainRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept
{
	const auto snapshot = m_recordingResources.load(std::memory_order_acquire);
	const auto* entry = snapshot ? snapshot->Find(resource) : nullptr;
	if (entry || !bCoordinatorRecording || !resource)
	{
		return entry ? entry->Lifetime->Retain() : nullptr;
	}

	m_owner.AssertAccess();
	std::scoped_lock lock(m_recordsMutex);
	const auto record = std::ranges::find_if(m_liveRecords, [resource](const auto* candidate) { return candidate->IsExposed() && candidate->Resource.Get() == resource.Value; });
	return record != m_liveRecords.end() ? (*record)->RecordingLifetime.Retain() : nullptr;
}
