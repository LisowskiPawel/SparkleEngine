#pragma once

#include "Descriptors/RhiDescriptorHandles.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>

class VulkanDescriptorHandles final
{
public:
	static RhiGpuDescriptorHandle MakeGpuDescriptorHandle(std::uint32_t index) noexcept;
	static bool DecodeGpuDescriptorHandle(RhiGpuDescriptorHandle handle, std::uint32_t& outIndex) noexcept;
	static RhiCpuDescriptorHandle MakeImageViewCpuHandle(VkImageView imageView) noexcept;
	static VkImageView DecodeImageViewCpuHandle(RhiCpuDescriptorHandle handle) noexcept;

	VulkanDescriptorHandles() = delete;
	~VulkanDescriptorHandles() = delete;

private:
	static constexpr std::uint64_t GpuDescriptorMagic = 0x5350564B00000000ull;
};
