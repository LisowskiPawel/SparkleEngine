#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <source_location>
#include <string>
#include <string_view>

namespace Logging
{
class LogCategory;
}

class VulkanResult final
{
public:
	VulkanResult() = delete;

	static bool Succeeded(VkResult result) noexcept;
	static void RequireSuccess(VkResult result, std::string_view operation, const Logging::LogCategory& logger, std::source_location caller = std::source_location::current()) noexcept;
	static const char* ToString(VkResult result) noexcept;
	static std::string FormatFailure(std::string_view operation, VkResult result);
};
