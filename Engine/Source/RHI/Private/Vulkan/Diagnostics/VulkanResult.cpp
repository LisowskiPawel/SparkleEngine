// Reports failed Vulkan calls by name and stops the program where the engine cannot continue.

#include "Vulkan/Diagnostics/VulkanResult.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <vulkan/vulkan.hpp>

#include <format>

bool VulkanResult::Succeeded(VkResult result) noexcept
{
	return result >= VK_SUCCESS;
}

std::string VulkanResult::ToString(VkResult result)
{
	return vk::to_string(static_cast<vk::Result>(result));
}

std::string VulkanResult::FormatFailure(std::string_view operation, VkResult result)
{
	return std::format("{} failed with Vulkan result {} ({})", operation, static_cast<int>(result), ToString(result));
}

void VulkanResult::RequireSuccess(VkResult result, std::string_view operation, const Logging::LogCategory& logger, std::source_location caller) noexcept
{
	if (!Succeeded(result))
	{
		Diagnostics::Fatal(logger, caller.file_name(), caller.line(), FormatFailure(operation, result));
	}
}
