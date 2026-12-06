#pragma once

#include <vector>

#include <spdlog/common.h>

namespace Logging
{
	spdlog::level::level_enum ReadConfiguredLoggerLevel() noexcept;
	std::vector<spdlog::sink_ptr> CreateLoggerSinks();
}
