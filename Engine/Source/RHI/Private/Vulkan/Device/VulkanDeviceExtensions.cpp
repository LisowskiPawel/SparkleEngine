// Lists the extensions that the Vulkan loader and a physical device offer.

#include "Vulkan/Device/VulkanDeviceExtensions.h"

#include "Vulkan/Diagnostics/VulkanResult.h"

#include <algorithm>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDeviceLogger, "RHI.Vulkan");

std::vector<VkExtensionProperties> VulkanDeviceExtensions::ReadInstance() noexcept
{
	std::uint32_t count = 0;
	VkResult result = vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
	VulkanResult::RequireSuccess(result, "vkEnumerateInstanceExtensionProperties", g_vulkanDeviceLogger);
	std::vector<VkExtensionProperties> extensions(count);
	result = vkEnumerateInstanceExtensionProperties(nullptr, &count, extensions.data());
	VulkanResult::RequireSuccess(result, "vkEnumerateInstanceExtensionProperties", g_vulkanDeviceLogger);
	return extensions;
}

std::vector<VkExtensionProperties> VulkanDeviceExtensions::ReadDevice(VkPhysicalDevice device) noexcept
{
	std::uint32_t count = 0;
	VkResult result = vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
	VulkanResult::RequireSuccess(result, "vkEnumerateDeviceExtensionProperties", g_vulkanDeviceLogger);
	std::vector<VkExtensionProperties> extensions(count);
	result = vkEnumerateDeviceExtensionProperties(device, nullptr, &count, extensions.data());
	VulkanResult::RequireSuccess(result, "vkEnumerateDeviceExtensionProperties", g_vulkanDeviceLogger);
	return extensions;
}

bool VulkanDeviceExtensions::Contains(std::span<const VkExtensionProperties> extensions, std::string_view name) noexcept
{
	return std::ranges::any_of(extensions, [name](const VkExtensionProperties& extension) { return name == extension.extensionName; });
}
