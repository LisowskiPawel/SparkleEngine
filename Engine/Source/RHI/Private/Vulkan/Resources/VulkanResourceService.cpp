// Creates the Vulkan side of the buffers and images that clients describe.

#include "Vulkan/Resources/VulkanResourceService.h"

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

VulkanResourceService::VulkanResourceService(VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	RhiResourceService(memoryAllocator, capabilities),
	m_memoryAllocator(memoryAllocator)
{
}

// An image always starts in the undefined layout; its first transition supplies the state that the caller tracks.
std::unique_ptr<GpuAllocationRecord> VulkanResourceService::CreateNativeTexture(
	const RhiTextureResourceDesc& desc,
	RhiResourceState,
	RhiMemoryResidencyClass residencyClass,
	std::wstring_view debugName)
{
	const VkImageCreateInfo createInfo = VulkanTypeConversions::BuildTextureCreateInfo(desc);
	return m_memoryAllocator.CreateImage(createInfo, {.ResidencyClass = residencyClass}, debugName);
}

std::unique_ptr<GpuAllocationRecord> VulkanResourceService::CreateNativeBuffer(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	const VkBufferCreateInfo createInfo = VulkanTypeConversions::BuildBufferCreateInfo(desc);
	return m_memoryAllocator.CreateBuffer(createInfo, {.ResidencyClass = residencyClass}, debugName);
}

RhiGpuVirtualAddress VulkanResourceService::GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept
{
	const auto* const record = static_cast<const VulkanGpuAllocationRecord*>(GetGpuAllocationRecord(resource));
	return record != nullptr ? record->Native.AccelerationStructureAddress : 0;
}

bool VulkanResourceService::SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept
{
	const VulkanGpuAllocationRecord* const record = m_memoryAllocator.FindAllocationRecord(resource);
	if (record == nullptr)
	{
		return false;
	}

	const bool bImage = record->Native.ResourceKind == VulkanGpuAllocationResourceKind::Image;
	const VkFlags storageUsage = bImage ? VkFlags{VK_IMAGE_USAGE_STORAGE_BIT} : VkFlags{VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
	return (record->Native.Usage & storageUsage) != 0;
}
