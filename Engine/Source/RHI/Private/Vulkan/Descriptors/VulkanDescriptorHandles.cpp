// Packs Vulkan image views and view slots into the neutral descriptor handles.

#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"

RhiGpuDescriptorHandle VulkanDescriptorHandles::MakeGpuDescriptorHandle(RhiResourceViewHandle view) noexcept
{
	auto gpuDescriptorHandle = RhiGpuDescriptorHandle{GpuDescriptorMagic | view.Value};
	return gpuDescriptorHandle;
}

RhiResourceViewHandle VulkanDescriptorHandles::DecodeGpuDescriptorHandle(RhiGpuDescriptorHandle handle) noexcept
{
	const bool bVulkanView = (handle.Value & 0xFFFFFFFF00000000ull) == GpuDescriptorMagic;
	const auto decodeGpuDescriptorHandle = bVulkanView ? RhiResourceViewHandle{static_cast<std::uint32_t>(handle.Value)} : RhiResourceViewHandle{};
	return decodeGpuDescriptorHandle;
}

RhiCpuDescriptorHandle VulkanDescriptorHandles::MakeImageViewCpuHandle(VkImageView imageView) noexcept
{
	auto imageViewCpuHandle = RhiCpuDescriptorHandle{reinterpret_cast<std::uintptr_t>(imageView)};
	return imageViewCpuHandle;
}

VkImageView VulkanDescriptorHandles::DecodeImageViewCpuHandle(RhiCpuDescriptorHandle handle) noexcept
{
	auto decodeImageViewCpuHandle = reinterpret_cast<VkImageView>(handle.Value);
	return decodeImageViewCpuHandle;
}
