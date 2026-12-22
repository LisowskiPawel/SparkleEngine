#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanDeviceExtensions.h"

#include "Vulkan/Core/VulkanResult.h"

#include <algorithm>

namespace VulkanDeviceExtensions
{
	std::vector<VkExtensionProperties> Read(VkPhysicalDevice device) noexcept
	{
		std::vector<VkExtensionProperties> extensions;
		VkResult result;
		do
		{
			std::uint32_t count = 0;
			result = vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
			if (!VulkanResult::Succeeded(result) || count == 0)
			{
				return {};
			}
			extensions.resize(count);
			result = vkEnumerateDeviceExtensionProperties(device, nullptr, &count, extensions.data());
			extensions.resize(count);
		} while (result == VK_INCOMPLETE);

		if (!VulkanResult::Succeeded(result))
		{
			return {};
		}
		return extensions;
	}

	bool Contains(std::span<const VkExtensionProperties> extensions, std::string_view name) noexcept
	{
		return std::ranges::any_of(extensions, [name](const VkExtensionProperties& extension) { return name == extension.extensionName; });
	}
}
