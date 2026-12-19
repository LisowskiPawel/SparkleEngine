#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <string_view>

namespace Logging
{
	class LogCategory;
}

namespace Diagnostics
{
	[[noreturn]] SPARKLE_CORE_API void Fatal(const Logging::LogCategory& category, const char* file, std::uint32_t line, std::string_view message) noexcept;
}
