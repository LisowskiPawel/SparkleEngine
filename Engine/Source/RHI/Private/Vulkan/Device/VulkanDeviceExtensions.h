// Lists the extensions that the Vulkan loader and a physical device offer.

#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <span>
#include <string_view>
#include <vector>

namespace VulkanDeviceExtensions
{
	std::vector<VkExtensionProperties> ReadInstance() noexcept;
	std::vector<VkExtensionProperties> ReadDevice(VkPhysicalDevice device) noexcept;
	bool Contains(std::span<const VkExtensionProperties> extensions, std::string_view name) noexcept;
}
