// Reports failed Vulkan calls by name and stops the program where the engine cannot continue.

#include "Vulkan/Diagnostics/VulkanResult.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <vulkan/vulkan.hpp>

#include <format>

bool VulkanResult::Succeeded(VkResult result) noexcept
{
	const bool bSucceeded = result >= VK_SUCCESS;
	return bSucceeded;
}

std::string VulkanResult::ToString(VkResult result)
{
	auto resolvedResult = vk::to_string(static_cast<vk::Result>(result));
	return resolvedResult;
}

std::string VulkanResult::FormatFailure(std::string_view operation, VkResult result)
{
	const auto text = ToString(result);
	auto formatFailure = std::format("{} failed with Vulkan result {} ({})", operation, static_cast<int>(result), text);
	return formatFailure;
}

void VulkanResult::RequireSuccess(VkResult result, std::string_view operation, const Logging::LogCategory& logger, std::source_location caller) noexcept
{
	const bool bSucceeded = Succeeded(result);
	if (!bSucceeded)
	{
		const auto failure = FormatFailure(operation, result);
		Diagnostics::Fatal(logger, caller.file_name(), caller.line(), failure);
	}
}
