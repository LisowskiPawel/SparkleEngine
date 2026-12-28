// Packs Vulkan image views and view slots into the neutral descriptor handles.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>

class VulkanDescriptorHandles final
{
public:
	static RhiGpuDescriptorHandle MakeGpuDescriptorHandle(RhiResourceViewHandle view) noexcept;
	static RhiResourceViewHandle DecodeGpuDescriptorHandle(RhiGpuDescriptorHandle handle) noexcept;
	static RhiCpuDescriptorHandle MakeImageViewCpuHandle(VkImageView imageView) noexcept;
	static VkImageView DecodeImageViewCpuHandle(RhiCpuDescriptorHandle handle) noexcept;

	VulkanDescriptorHandles() = delete;
	~VulkanDescriptorHandles() = delete;

private:
	static constexpr std::uint64_t GpuDescriptorMagic = 0x5350564B00000000ull;
};
