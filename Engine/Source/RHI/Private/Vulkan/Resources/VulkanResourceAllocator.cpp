// Creates the Vulkan side of the buffers and images that clients describe.

#include "Vulkan/Resources/VulkanResourceAllocator.h"

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

VulkanResourceAllocator::VulkanResourceAllocator(VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	RhiResourceAllocator(memoryAllocator, capabilities),
	m_memoryAllocator(memoryAllocator)
{
}

// An image always starts in the undefined layout; its first transition supplies the state that the caller tracks.
std::unique_ptr<GpuAllocationRecord> VulkanResourceAllocator::CreateNativeTexture(
	const RhiTextureResourceDesc& desc,
	RhiResourceState,
	RhiMemoryResidencyClass residencyClass,
	std::wstring_view debugName)
{
	const VkImageCreateInfo createInfo = VulkanTypeConversions::BuildTextureCreateInfo(desc);
	auto nativeTexture = m_memoryAllocator.CreateImage(createInfo, {.ResidencyClass = residencyClass}, debugName);
	return nativeTexture;
}

std::unique_ptr<GpuAllocationRecord> VulkanResourceAllocator::CreateNativeBuffer(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	const VkBufferCreateInfo createInfo = VulkanTypeConversions::BuildBufferCreateInfo(desc);
	auto nativeBuffer = m_memoryAllocator.CreateBuffer(createInfo, {.ResidencyClass = residencyClass}, debugName);
	return nativeBuffer;
}

RhiGpuVirtualAddress VulkanResourceAllocator::GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept
{
	const auto gpuAllocationRecord = GetGpuAllocationRecord(resource);
	const auto* const record = static_cast<const VulkanGpuAllocationRecord*>(gpuAllocationRecord);
	const auto accelerationStructureAddress = record != nullptr ? record->AccelerationStructureAddress : 0;
	return accelerationStructureAddress;
}

bool VulkanResourceAllocator::SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept
{
	const VulkanGpuAllocationRecord* const record = m_memoryAllocator.FindAllocationRecord(resource);
	const bool bMissingRecord = record == nullptr;
	if (bMissingRecord)
	{
		return false;
	}

	const bool bImage = record->Native.ResourceKind == VulkanGpuAllocationResourceKind::Image;
	const VkFlags storageUsage = bImage ? VkFlags{VK_IMAGE_USAGE_STORAGE_BIT} : VkFlags{VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
	const bool bUnorderedAccess = (record->Usage & storageUsage) != 0;
	return bUnorderedAccess;
}
