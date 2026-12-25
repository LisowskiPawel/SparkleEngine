// Whole-file reads and writes, including replacing a file so that readers never see it half written.

#pragma once

#include "Core/Public/CoreAPI.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <cstddef>
#include <filesystem>
#include <limits>
#include <span>
#include <string>
#include <string_view>

namespace Files
{
	SPARKLE_CORE_API std::string ReadFileText(const std::filesystem::path& path, std::size_t maximumBytes = (std::numeric_limits<std::size_t>::max)());
	SPARKLE_CORE_API void WriteFileBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, FileWriteMode mode = FileWriteMode::Replace);
	SPARKLE_CORE_API void WriteFileTextAtomic(const std::filesystem::path& path, std::string_view text);
	SPARKLE_CORE_API std::filesystem::path BuildTemporaryPath(const std::filesystem::path& path, std::string_view suffix = ".tmp");
	SPARKLE_CORE_API void PublishTemporaryFile(const std::filesystem::path& temporaryPath, const std::filesystem::path& finalPath);
	SPARKLE_CORE_API void CleanupTemporaryFile(const std::filesystem::path& temporaryPath) noexcept;
}
