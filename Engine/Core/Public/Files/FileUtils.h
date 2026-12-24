#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstddef>
#include <filesystem>
#include <limits>
#include <span>
#include <string>
#include <string_view>

namespace Files
{
	SPARKLE_CORE_API bool TryReadAllText(const std::filesystem::path& path, std::string& outText, std::string& outErrorMessage, std::size_t maximumBytes = (std::numeric_limits<std::size_t>::max)());
	SPARKLE_CORE_API bool TryWriteAllBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage);
	SPARKLE_CORE_API bool TryWriteNewFileDurable(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage);
	SPARKLE_CORE_API bool TryWriteAllText(const std::filesystem::path& path, std::string_view text, std::string& outErrorMessage);
	SPARKLE_CORE_API bool TryWriteAllTextAtomic(const std::filesystem::path& path, std::string_view text, std::string& outErrorMessage);
	SPARKLE_CORE_API std::filesystem::path BuildTemporaryPath(const std::filesystem::path& path, std::string_view suffix = ".tmp");
	SPARKLE_CORE_API bool TryFinalizeTemporaryFile(const std::filesystem::path& temporaryPath, const std::filesystem::path& finalPath, std::string& outErrorMessage);
	SPARKLE_CORE_API void CleanupTemporaryFile(const std::filesystem::path& temporaryPath) noexcept;
}
