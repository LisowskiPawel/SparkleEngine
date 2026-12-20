#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"

RhiGpuDescriptorHandle VulkanDescriptorHandles::MakeGpuDescriptorHandle(std::uint32_t index) noexcept
{
	return RhiGpuDescriptorHandle{GpuDescriptorMagic | static_cast<std::uint64_t>(index + 1u)};
}

bool VulkanDescriptorHandles::DecodeGpuDescriptorHandle(RhiGpuDescriptorHandle handle, std::uint32_t& outIndex) noexcept
{
	if ((handle.Value & 0xFFFFFFFF00000000ull) != GpuDescriptorMagic)
	{
		return false;
	}
	const std::uint32_t encodedIndex = static_cast<std::uint32_t>(handle.Value & 0xFFFFFFFFull);
	if (encodedIndex == 0)
	{
		return false;
	}
	outIndex = encodedIndex - 1u;
	return true;
}

RhiCpuDescriptorHandle VulkanDescriptorHandles::MakeImageViewCpuHandle(VkImageView imageView) noexcept
{
	return RhiCpuDescriptorHandle{reinterpret_cast<std::uintptr_t>(imageView)};
}

VkImageView VulkanDescriptorHandles::DecodeImageViewCpuHandle(RhiCpuDescriptorHandle handle) noexcept
{
	return reinterpret_cast<VkImageView>(handle.Value);
}
