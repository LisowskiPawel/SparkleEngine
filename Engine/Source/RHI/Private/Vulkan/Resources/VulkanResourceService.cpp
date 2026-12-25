#include "Vulkan/Resources/VulkanResourceService.h"

#include "Validation/RhiValidation.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

VulkanResourceService::VulkanResourceService(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	m_device(device),
	m_memoryAllocator(memoryAllocator),
	m_capabilities(capabilities)
{
}

RhiOwnedResourceHandle VulkanResourceService::CreateTextureResource(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	(void) initialState;
	if (!RhiValidation::IsTextureResourceDescUsable(m_capabilities, desc))
	{
		return {};
	}

	const VkImageCreateInfo imageCreateInfo = VulkanTypeConversions::BuildTextureCreateInfo(desc);
	return {m_memoryAllocator.CreateImage(imageCreateInfo, {.ResidencyClass = residencyClass}, debugName).release()};
}

RhiOwnedResourceHandle VulkanResourceService::CreateBufferResource(const RhiBufferResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	(void) initialState;
	if (desc.SizeInBytes == 0)
	{
		return {};
	}

	const VkBufferCreateInfo bufferCreateInfo = VulkanTypeConversions::BuildBufferCreateInfo(desc);
	return {m_memoryAllocator.CreateBuffer(bufferCreateInfo, {.ResidencyClass = residencyClass}, debugName).release()};
}

bool VulkanResourceService::WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept
{
	VulkanGpuAllocationRecord* const record = GetVulkanGpuAllocationRecord(resource);
	return record != nullptr && m_memoryAllocator.WriteAllocation(*record, data, sizeInBytes, destinationOffsetInBytes);
}

void VulkanResourceService::ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept
{
	std::unique_ptr<VulkanGpuAllocationRecord> record(GetVulkanGpuAllocationRecord(resource));
	if (record == nullptr)
	{
		return;
	}

	m_memoryAllocator.QueueDestroyResource(std::move(record));
	DrainCompletedResourceReleases();
}

void VulkanResourceService::DrainCompletedResourceReleases() noexcept
{
	std::array<std::uint64_t, RhiQueueTypeCount> completedValues{};
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		completedValues[queueIndex] = m_device.GetCommandQueue(static_cast<RhiQueueType>(queueIndex)).GetCompletedSubmissionValue();
	}
	m_memoryAllocator.DrainCompletedReleases(completedValues);
}

RhiResourceHandle VulkanResourceService::GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept
{
	VulkanGpuAllocationRecord* const record = GetVulkanGpuAllocationRecord(resource);
	return record != nullptr ? GetVulkanResourceHandle(*record) : RhiResourceHandle{};
}

RhiGpuVirtualAddress VulkanResourceService::GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept
{
	VulkanGpuAllocationRecord* const record = GetVulkanGpuAllocationRecord(resource);
	return record != nullptr ? record->Native.AccelerationStructureAddress : 0;
}

RhiResourceAllocationInfo VulkanResourceService::GetTextureAllocationInfo(const RhiTextureResourceDesc& desc) const noexcept
{
	if (desc.Width == 0 || desc.Height == 0 || desc.Format == PixelFormat::Unknown)
	{
		return {};
	}

	const VkImageCreateInfo imageCreateInfo = VulkanTypeConversions::BuildTextureCreateInfo(desc);
	const auto requirements = m_memoryAllocator.GetMemoryRequirements(imageCreateInfo);
	return {.SizeInBytes = requirements.size, .Alignment = requirements.alignment};
}

RhiResourceAllocationInfo VulkanResourceService::GetBufferAllocationInfo(const RhiBufferResourceDesc& desc) const noexcept
{
	if (desc.SizeInBytes == 0)
	{
		return {};
	}

	const VkBufferCreateInfo bufferCreateInfo = VulkanTypeConversions::BuildBufferCreateInfo(desc);
	const auto requirements = m_memoryAllocator.GetMemoryRequirements(bufferCreateInfo);
	return {.SizeInBytes = requirements.size, .Alignment = requirements.alignment};
}

RhiOwnedMemoryBlockHandle VulkanResourceService::CreateTransientMemoryBlock(RhiTransientAllocationPool pool, std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName)
{
	if (sizeInBytes == 0)
	{
		return {};
	}

	(void) pool;
	return {m_memoryAllocator.CreateTransientMemoryBlock(sizeInBytes, alignment, debugName).release()};
}

void VulkanResourceService::ReleaseTransientMemoryBlock(RhiOwnedMemoryBlockHandle memoryBlock) noexcept
{
	std::unique_ptr<VulkanGpuMemoryBlockRecord> record(GetVulkanGpuMemoryBlockRecord(memoryBlock));
	if (record == nullptr)
	{
		return;
	}

	m_memoryAllocator.QueueDestroyMemoryBlock(std::move(record));
	DrainCompletedResourceReleases();
}

RhiOwnedResourceHandle VulkanResourceService::CreateAliasingTextureResource(
	RhiOwnedMemoryBlockHandle memoryBlock,
	std::uint64_t memoryBlockOffset,
	const RhiTransientTextureAllocationDesc& desc,
	std::wstring_view debugName)
{
	VulkanGpuMemoryBlockRecord* const memoryBlockRecord = GetVulkanGpuMemoryBlockRecord(memoryBlock);
	const bool bUsableTexture = RhiValidation::IsTextureResourceDescUsable(m_capabilities, desc.ResourceDesc);
	if (memoryBlockRecord == nullptr || !bUsableTexture)
	{
		return {};
	}

	const VkImageCreateInfo imageCreateInfo = VulkanTypeConversions::BuildTextureCreateInfo(desc.ResourceDesc);
	const VulkanMemoryRequest request{.MemoryBlock = memoryBlockRecord, .MemoryBlockOffset = memoryBlockOffset};
	return {m_memoryAllocator.CreateImage(imageCreateInfo, request, debugName).release()};
}

RhiOwnedResourceHandle VulkanResourceService::CreateAliasingBufferResource(
	RhiOwnedMemoryBlockHandle memoryBlock,
	std::uint64_t memoryBlockOffset,
	const RhiTransientBufferAllocationDesc& desc,
	std::wstring_view debugName)
{
	VulkanGpuMemoryBlockRecord* const memoryBlockRecord = GetVulkanGpuMemoryBlockRecord(memoryBlock);
	if (memoryBlockRecord == nullptr || desc.ResourceDesc.SizeInBytes == 0)
	{
		return {};
	}

	const VkBufferCreateInfo bufferCreateInfo = VulkanTypeConversions::BuildBufferCreateInfo(desc.ResourceDesc);
	const VulkanMemoryRequest request{.MemoryBlock = memoryBlockRecord, .MemoryBlockOffset = memoryBlockOffset};
	return {m_memoryAllocator.CreateBuffer(bufferCreateInfo, request, debugName).release()};
}

bool VulkanResourceService::SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept
{
	const VulkanGpuAllocationRecord* const record = m_memoryAllocator.FindAllocationRecord(resource);
	if (record == nullptr)
	{
		return false;
	}

	switch (record->Native.ResourceKind)
	{
		case VulkanGpuAllocationResourceKind::Image:
			return (record->Native.Usage & VK_IMAGE_USAGE_STORAGE_BIT) != 0;
		case VulkanGpuAllocationResourceKind::Buffer:
			return (record->Native.Usage & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) != 0;
		case VulkanGpuAllocationResourceKind::Unknown:
		default:
			return false;
	}
}
