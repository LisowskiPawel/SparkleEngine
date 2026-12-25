// Engine logging: named log categories and the destinations their messages reach.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <filesystem>
#include <memory>
#include <string_view>

#include <spdlog/spdlog.h>

namespace Logging
{
	using LogCategory = std::shared_ptr<spdlog::logger>;

	SPARKLE_CORE_API void ConfigureFileLogging(const std::filesystem::path& directory) noexcept;
	SPARKLE_CORE_API LogCategory CreateLogCategory(std::string_view name) noexcept;
}

#define SPARKLE_DEFINE_LOG_CATEGORY_STATIC(category_name, logger_name) static const auto category_name = ::Logging::CreateLogCategory(logger_name)
