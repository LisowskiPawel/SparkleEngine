// Allocates D3D12 buffers, textures and transient heaps through D3D12MA in the state each heap requires.

#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

#include "Core/Public/Strings/StringUtils.h"
#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12Result.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#endif

#include <D3D12MemAlloc.h>

#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12MemoryLogger, "RHI.D3D12.Memory");

static D3D12MA::ALLOCATION_DESC ToAllocationDesc(RhiMemoryResidencyClass residencyClass) noexcept
{
	switch (residencyClass)
	{
		case RhiMemoryResidencyClass::DeviceLocalDedicated:
		{
			D3D12MA::ALLOCATION_DESC allocationDesc = {.Flags = D3D12MA::ALLOCATION_FLAG_COMMITTED, .HeapType = D3D12_HEAP_TYPE_DEFAULT};
			return allocationDesc;
		}

		case RhiMemoryResidencyClass::HostUpload:
		{
			D3D12MA::ALLOCATION_DESC allocationDesc = {.HeapType = D3D12_HEAP_TYPE_UPLOAD};
			return allocationDesc;
		}

		case RhiMemoryResidencyClass::HostReadback:
		{
			D3D12MA::ALLOCATION_DESC allocationDesc = {.HeapType = D3D12_HEAP_TYPE_READBACK};
			return allocationDesc;
		}

		case RhiMemoryResidencyClass::DeviceLocal:
		default:
		{
			D3D12MA::ALLOCATION_DESC allocationDesc = {.HeapType = D3D12_HEAP_TYPE_DEFAULT};
			return allocationDesc;
		}
	}
}

// The CPU-visible heaps fix the state of their buffers. In a default heap a buffer always starts in COMMON, whatever
// state is asked for, and the first access promotes it.
static D3D12_RESOURCE_STATES GetInitialBufferState(D3D12_HEAP_TYPE heapType) noexcept
{
	switch (heapType)
	{
		case D3D12_HEAP_TYPE_UPLOAD:
			return D3D12_RESOURCE_STATE_GENERIC_READ;
		case D3D12_HEAP_TYPE_READBACK:
			return D3D12_RESOURCE_STATE_COPY_DEST;
		default:
			return D3D12_RESOURCE_STATE_COMMON;
	}
}

D3D12GpuMemoryAllocator::D3D12GpuMemoryAllocator(D3D12Device& device) noexcept :
	GpuMemoryAllocator(device.GetCommandQueues()),
	m_device(device)
{
	const D3D12MA::ALLOCATOR_DESC allocatorDesc{.Flags = D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS, .pDevice = device.GetNativeDevice().Get(), .pAdapter = device.GetAdapter().Get()};
	const HRESULT result = D3D12MA::CreateAllocator(&allocatorDesc, m_allocator.ReleaseAndGetAddressOf());
	D3D12Result::RequireSuccess(result, "D3D12MA::CreateAllocator", g_d3d12MemoryLogger);
}

D3D12GpuMemoryAllocator::~D3D12GpuMemoryAllocator() noexcept
{
	DestroyPendingRecords();
}

void D3D12GpuMemoryAllocator::SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept
{
	AssertOwner();
	m_allocator->SetCurrentFrameIndex(frameIndex);
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateBuffer(const D3D12_RESOURCE_DESC& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) noexcept
{
	const D3D12MA::ALLOCATION_DESC allocationDesc = ToAllocationDesc(residencyClass);
	const D3D12_RESOURCE_STATES initialState = GetInitialBufferState(allocationDesc.HeapType);
	auto record = std::make_unique<D3D12GpuAllocationRecord>();
	auto buffer = CreateResource(std::move(record), desc, allocationDesc, initialState, nullptr, debugName);
	return buffer;
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateAccelerationStructure(std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept
{
	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(sizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
	const D3D12MA::ALLOCATION_DESC allocationDesc = ToAllocationDesc(RhiMemoryResidencyClass::DeviceLocal);
	auto record = std::make_unique<D3D12GpuAllocationRecord>();
	auto accelerationStructure = CreateResource(std::move(record), desc, allocationDesc, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, nullptr, debugName);
	return accelerationStructure;
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateTexture(
	const D3D12_RESOURCE_DESC& desc,
	D3D12_RESOURCE_STATES initialState,
	const D3D12_CLEAR_VALUE* optimizedClearValue,
	RhiMemoryResidencyClass residencyClass,
	std::wstring_view debugName) noexcept
{
	const D3D12MA::ALLOCATION_DESC allocationDesc = ToAllocationDesc(residencyClass);
	auto record = std::make_unique<D3D12GpuAllocationRecord>();
	auto result = CreateResource(std::move(record), desc, allocationDesc, initialState, optimizedClearValue, debugName);
	return result;
}

std::unique_ptr<GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateHostBuffer(GpuHostBufferKind kind, std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept
{
	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(sizeInBytes);
	const D3D12MA::ALLOCATION_DESC allocationDesc = ToAllocationDesc(kind == GpuHostBufferKind::Readback ? RhiMemoryResidencyClass::HostReadback : RhiMemoryResidencyClass::HostUpload);
	const D3D12_RESOURCE_STATES initialState = GetInitialBufferState(allocationDesc.HeapType);
	auto record = std::make_unique<D3D12GpuAllocationRecord>();
	record->bRecordingSlotOwned = kind == GpuHostBufferKind::RecordingUpload;
	auto hostBuffer = CreateResource(std::move(record), desc, allocationDesc, initialState, nullptr, debugName);
	return hostBuffer;
}

RhiGpuVirtualAddress D3D12GpuMemoryAllocator::GetBufferAddress(const GpuAllocationRecord& buffer) const noexcept
{
	auto bufferAddress = static_cast<const D3D12GpuAllocationRecord&>(buffer).Resource->GetGPUVirtualAddress();
	return bufferAddress;
}

bool D3D12GpuMemoryAllocator::FlushMappedRange(const GpuAllocationRecord&, std::uint64_t, std::uint64_t) noexcept
{
	// ExecuteCommandLists makes earlier writes to an upload heap visible to the GPU.
	return true;
}

bool D3D12GpuMemoryAllocator::InvalidateMappedRange(const GpuAllocationRecord& buffer) noexcept
{
	// A nested Map makes GPU writes visible on adapters whose readback heaps are not coherent.
	ID3D12Resource& resource = *static_cast<const D3D12GpuAllocationRecord&>(buffer).Resource.Get();
	const auto result = resource.Map(0, nullptr, nullptr);
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		return false;
	}

	constexpr D3D12_RANGE writtenRange{0, 0};
	resource.Unmap(0, &writtenRange);

	return true;
}

std::unique_ptr<D3D12GpuAllocationRecord> D3D12GpuMemoryAllocator::CreateResource(
	std::unique_ptr<D3D12GpuAllocationRecord> record,
	const D3D12_RESOURCE_DESC& desc,
	const D3D12MA::ALLOCATION_DESC& allocationDesc,
	D3D12_RESOURCE_STATES initialState,
	const D3D12_CLEAR_VALUE* optimizedClearValue,
	std::wstring_view debugName) noexcept
{
	HRESULT result = m_allocator->CreateResource(
		&allocationDesc,
		&desc,
		initialState,
		optimizedClearValue,
		record->Allocation.ReleaseAndGetAddressOf(),
		IID_PPV_ARGS(record->Resource.ReleaseAndGetAddressOf()));

	const bool bAllocated = SUCCEEDED(result) && allocationDesc.HeapType != D3D12_HEAP_TYPE_DEFAULT;
	if (bAllocated)
	{
		// The mapping lasts until the resource is destroyed, which also ends it.
		void* mapping = nullptr;
		const D3D12_RANGE readRange{0, 0};
		result = record->Resource->Map(0, &readRange, &mapping);
		record->CpuMemory = {static_cast<std::byte*>(mapping), static_cast<std::size_t>(desc.Width)};
	}

	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		const std::string debugNameText = Strings::ToNarrow(debugName);
		SPDLOG_LOGGER_WARN(
			g_d3d12MemoryLogger,
			"D3D12 allocation failed: hr=0x{:08X} bytes={} heapType={} name='{}'",
			static_cast<std::uint32_t>(result),
			static_cast<std::uint64_t>(desc.Width),
			static_cast<int>(allocationDesc.HeapType),
			debugNameText);
		m_device.LogCrashDiagnostics();
		return {};
	}

	RegisterResource(*record, debugName);
	record->Allocation->SetName(std::wstring(debugName).c_str());
	return record;
}

void D3D12GpuMemoryAllocator::RegisterResource(D3D12GpuAllocationRecord& record, std::wstring_view debugName) noexcept
{
	ID3D12Resource* const resource = record.Resource.Get();
	resource->SetName(std::wstring(debugName).c_str());

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	D3D12GpuCrash::Resource(resource);
#endif

	RegisterRecord(record, RhiResourceHandle{resource});
}
