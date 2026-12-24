#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <span>
#include <string_view>
#include <vector>

namespace VulkanDeviceExtensions
{
	std::vector<VkExtensionProperties> Read(VkPhysicalDevice device) noexcept;
	bool Contains(std::span<const VkExtensionProperties> extensions, std::string_view name) noexcept;
}
