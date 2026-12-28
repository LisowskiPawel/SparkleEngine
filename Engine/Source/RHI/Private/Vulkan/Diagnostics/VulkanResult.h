// Reports failed Vulkan calls by name and stops the program where the engine cannot continue.

#pragma once

#include "Core/Public/Diagnostics/Logger.h"
#include "Vulkan/VulkanIncludes.h"

#include <source_location>
#include <string>
#include <string_view>

class VulkanResult final
{
public:
	VulkanResult() = delete;

	static bool Succeeded(VkResult result) noexcept;
	static void RequireSuccess(VkResult result, std::string_view operation, const Logging::LogCategory& logger, std::source_location caller = std::source_location::current()) noexcept;
	static std::string ToString(VkResult result);
	static std::string FormatFailure(std::string_view operation, VkResult result);
};
