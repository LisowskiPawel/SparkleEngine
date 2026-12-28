// Packs Vulkan image views and view slots into the neutral descriptor handles.

#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"

RhiGpuDescriptorHandle VulkanDescriptorHandles::MakeGpuDescriptorHandle(RhiResourceViewHandle view) noexcept
{
	return RhiGpuDescriptorHandle{GpuDescriptorMagic | view.Value};
}

RhiResourceViewHandle VulkanDescriptorHandles::DecodeGpuDescriptorHandle(RhiGpuDescriptorHandle handle) noexcept
{
	const bool bVulkanView = (handle.Value & 0xFFFFFFFF00000000ull) == GpuDescriptorMagic;
	return bVulkanView ? RhiResourceViewHandle{static_cast<std::uint32_t>(handle.Value)} : RhiResourceViewHandle{};
}

RhiCpuDescriptorHandle VulkanDescriptorHandles::MakeImageViewCpuHandle(VkImageView imageView) noexcept
{
	return RhiCpuDescriptorHandle{reinterpret_cast<std::uintptr_t>(imageView)};
}

VkImageView VulkanDescriptorHandles::DecodeImageViewCpuHandle(RhiCpuDescriptorHandle handle) noexcept
{
	return reinterpret_cast<VkImageView>(handle.Value);
}
