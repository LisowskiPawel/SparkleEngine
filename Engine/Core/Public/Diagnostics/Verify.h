#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <memory>
#include <string_view>

namespace spdlog
{
	class logger;
}

namespace Diagnostics
{
	[[noreturn]] SPARKLE_CORE_API void Fatal(const std::shared_ptr<spdlog::logger>& category, const char* file, std::uint32_t line, std::string_view message) noexcept;
}
