#include "D3D12/Resources/D3D12ResourceService.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "Diagnostics/RhiDiagnosticMessage.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Validation/RhiValidation.h"

#include <algorithm>
#include <cstring>
#include <d3d12.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogD3D12Diagnostics, "RHI.D3D12.Diagnostics");

D3D12ResourceService::D3D12ResourceService(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	m_device(device),
	m_memoryAllocator(memoryAllocator),
	m_capabilities(capabilities)
{
}

RhiOwnedResourceHandle D3D12ResourceService::CreateTextureResource(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	if (!RhiValidation::IsTextureResourceDescUsable(m_capabilities, desc))
	{
		return {};
	}

	const D3D12_RESOURCE_DESC resourceDesc = D3D12TypeConversions::BuildTextureResourceDesc(desc);
	const D3D12_RESOURCE_STATES resourceState = D3D12TypeConversions::ToResourceStates(initialState);
	const std::wstring_view resourceName = debugName.empty() ? L"TextureResource" : debugName;
	return {m_memoryAllocator.CreateResource(resourceDesc, resourceState, residencyClass, resourceName).release()};
}

RhiOwnedResourceHandle D3D12ResourceService::CreateBufferResource(const RhiBufferResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	if (desc.SizeInBytes == 0)
	{
		return {};
	}

	const D3D12_RESOURCE_DESC resourceDesc = D3D12TypeConversions::BuildBufferResourceDesc(desc);
	const D3D12_RESOURCE_STATES resourceState = residencyClass == RhiMemoryResidencyClass::HostUpload ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12TypeConversions::ToResourceStates(initialState);
	const std::wstring_view resourceName = debugName.empty() ? L"BufferResource" : debugName;
	auto record = m_memoryAllocator.CreateResource(resourceDesc, resourceState, residencyClass, resourceName);
	if (record == nullptr && residencyClass == RhiMemoryResidencyClass::HostUpload)
	{
		CollectCrashDiagnosticsOnce();
	}

	return {record.release()};
}

bool D3D12ResourceService::WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept
{
	D3D12GpuAllocationRecord* const record = GetD3D12GpuAllocationRecord(resource);
	if (record == nullptr || data == nullptr || sizeInBytes == 0)
	{
		return false;
	}
	const D3D12_RESOURCE_DESC resourceDesc = record->Resource->GetDesc();
	const bool bBufferWriteInRange = destinationOffsetInBytes <= resourceDesc.Width && sizeInBytes <= resourceDesc.Width - destinationOffsetInBytes;

	if (!bBufferWriteInRange)
	{
		return false;
	}

	void* mappedData = nullptr;
	const D3D12_RANGE readRange{0, 0};
	if (FAILED(record->Resource->Map(0, &readRange, &mappedData)))
	{
		return false;
	}

	std::memcpy(static_cast<std::byte*>(mappedData) + destinationOffsetInBytes, data, sizeInBytes);
	const D3D12_RANGE writtenRange{destinationOffsetInBytes, destinationOffsetInBytes + sizeInBytes};
	record->Resource->Unmap(0, &writtenRange);
	return true;
}

void D3D12ResourceService::ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept
{
	std::unique_ptr<D3D12GpuAllocationRecord> ownedRecord(GetD3D12GpuAllocationRecord(resource));
	if (ownedRecord == nullptr)
	{
		return;
	}

	DrainCompletedResourceReleases();
	ownedRecord->bPendingRelease = true;
	m_pendingOwnedResourceReleases.push_back(std::move(ownedRecord));
}

void D3D12ResourceService::DrainCompletedResourceReleases() noexcept
{
	if (m_pendingOwnedResourceReleases.empty() && m_pendingOwnedMemoryBlockReleases.empty())
	{
		return;
	}

	std::array<std::uint64_t, RhiQueueTypeCount> completedValues{};
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		completedValues[queueIndex] = m_device.GetCompletedSubmissionValue(static_cast<RhiQueueType>(queueIndex));
	}

	std::erase_if(m_pendingOwnedResourceReleases, [&completedValues](const std::unique_ptr<D3D12GpuAllocationRecord>& resource) { return resource->RecordingLifetime.CanRetire(completedValues); });
	std::erase_if(
		m_pendingOwnedMemoryBlockReleases,
		[&completedValues](const std::unique_ptr<D3D12GpuMemoryBlockRecord>& heap) { return heap->AliasingResourceCount == 0 && heap->RecordingLifetime.CanRetire(completedValues); });
}

RhiResourceHandle D3D12ResourceService::GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept
{
	return RhiResourceHandle{GetD3D12Resource(resource)};
}

RhiGpuVirtualAddress D3D12ResourceService::GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept
{
	ID3D12Resource* const nativeResource = GetD3D12Resource(resource);
	return nativeResource != nullptr ? nativeResource->GetGPUVirtualAddress() : 0;
}

RhiResourceAllocationInfo D3D12ResourceService::GetAllocationInfo(const D3D12_RESOURCE_DESC& desc) const noexcept
{
	const D3D12_RESOURCE_ALLOCATION_INFO info = m_device.GetNativeDevice()->GetResourceAllocationInfo(0, 1, &desc);
	return {.SizeInBytes = info.SizeInBytes, .Alignment = info.Alignment};
}

RhiResourceAllocationInfo D3D12ResourceService::GetTextureAllocationInfo(const RhiTextureResourceDesc& desc) const noexcept
{
	const D3D12_RESOURCE_DESC nativeDesc = D3D12TypeConversions::BuildTextureResourceDesc(desc);
	return GetAllocationInfo(nativeDesc);
}

RhiResourceAllocationInfo D3D12ResourceService::GetBufferAllocationInfo(const RhiBufferResourceDesc& desc) const noexcept
{
	const D3D12_RESOURCE_DESC nativeDesc = D3D12TypeConversions::BuildBufferResourceDesc(desc);
	return GetAllocationInfo(nativeDesc);
}

RhiOwnedMemoryBlockHandle D3D12ResourceService::CreateTransientMemoryBlock(RhiTransientAllocationPool pool, std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName)
{
	if (sizeInBytes == 0)
	{
		return {};
	}

	const std::wstring_view heapName = debugName.empty() ? L"TransientMemoryBlock" : debugName;
	return {m_memoryAllocator.CreateTransientMemoryBlock(pool, sizeInBytes, alignment, heapName).release()};
}

void D3D12ResourceService::ReleaseTransientMemoryBlock(RhiOwnedMemoryBlockHandle memoryBlock) noexcept
{
	std::unique_ptr<D3D12GpuMemoryBlockRecord> ownedMemoryBlock(GetD3D12GpuMemoryBlockRecord(memoryBlock));
	if (ownedMemoryBlock == nullptr)
	{
		return;
	}

	DrainCompletedResourceReleases();
	m_pendingOwnedMemoryBlockReleases.push_back(std::move(ownedMemoryBlock));
}

RhiOwnedResourceHandle D3D12ResourceService::CreateAliasingTextureResource(
	RhiOwnedMemoryBlockHandle memoryBlock,
	std::uint64_t memoryBlockOffset,
	const RhiTransientTextureAllocationDesc& desc,
	std::wstring_view debugName)
{
	D3D12GpuMemoryBlockRecord* const ownedMemoryBlock = GetD3D12GpuMemoryBlockRecord(memoryBlock);
	const bool bUsableTexture = RhiValidation::IsTextureResourceDescUsable(m_capabilities, desc.ResourceDesc);
	if (ownedMemoryBlock == nullptr || !bUsableTexture)
	{
		return {};
	}

	const D3D12_RESOURCE_DESC resourceDesc = D3D12TypeConversions::BuildTextureResourceDesc(desc.ResourceDesc);
	const D3D12_RESOURCE_STATES resourceState = D3D12TypeConversions::ToResourceStates(desc.InitialState);
	const D3D12_CLEAR_VALUE clearValue = D3D12TypeConversions::BuildClearValue(desc.ClearValue);
	const D3D12_CLEAR_VALUE* clearValuePtr = desc.ClearValue.ValueType == RhiOptimizedClearValue::Type::None ? nullptr : &clearValue;
	const std::wstring_view resourceName = debugName.empty() ? L"AliasingTexture" : debugName;
	return {m_memoryAllocator.CreateAliasingResource(*ownedMemoryBlock, memoryBlockOffset, resourceDesc, resourceState, clearValuePtr, resourceName).release()};
}

RhiOwnedResourceHandle D3D12ResourceService::CreateAliasingBufferResource(
	RhiOwnedMemoryBlockHandle memoryBlock,
	std::uint64_t memoryBlockOffset,
	const RhiTransientBufferAllocationDesc& desc,
	std::wstring_view debugName)
{
	D3D12GpuMemoryBlockRecord* const ownedMemoryBlock = GetD3D12GpuMemoryBlockRecord(memoryBlock);
	if (ownedMemoryBlock == nullptr)
	{
		return {};
	}

	const D3D12_RESOURCE_DESC resourceDesc = D3D12TypeConversions::BuildBufferResourceDesc(desc.ResourceDesc);
	const D3D12_RESOURCE_STATES resourceState = D3D12TypeConversions::ToResourceStates(desc.InitialState);
	const std::wstring_view resourceName = debugName.empty() ? L"AliasingBuffer" : debugName;
	return {m_memoryAllocator.CreateAliasingResource(*ownedMemoryBlock, memoryBlockOffset, resourceDesc, resourceState, nullptr, resourceName).release()};
}

bool D3D12ResourceService::SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept
{
	ID3D12Resource* const nativeResource = static_cast<ID3D12Resource*>(resource.Value);
	return nativeResource != nullptr && (nativeResource->GetDesc().Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) != 0;
}

void D3D12ResourceService::CollectCrashDiagnosticsOnce() noexcept
{
	if (m_bCrashDiagnosticsCollected || !m_device.SupportsCrashDiagnostics())
	{
		return;
	}

	m_bCrashDiagnosticsCollected = true;
	m_device.CollectCrashDiagnostics();

	RhiDiagnosticMessage message{};
	while (m_device.TryPopDebugMessage(message))
	{
		SPDLOG_LOGGER_WARN(LogD3D12Diagnostics, "{}", message.Text);
	}
}
