// Whole-file reads and writes, including replacing a file so that readers never see it half written.

#include "Core/Public/Files/FileUtils.h"

#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Windows/WindowsError.h"

#include <atomic>
#include <format>

namespace Files
{
	std::string ReadFileText(const std::filesystem::path& path, std::size_t maximumBytes)
	{
		const MappedFile file(path, maximumBytes);
		const std::span<const std::uint8_t> bytes = file.GetBytes();
		return std::string(bytes.begin(), bytes.end());
	}

	void WriteFileBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, FileWriteMode mode)
	{
		BinaryFileWriter writer(path, mode);
		writer.WriteBytes(bytes.data(), bytes.size());
		writer.Close();
	}

	void WriteFileTextAtomic(const std::filesystem::path& path, std::string_view text)
	{
		static std::atomic_uint64_t nextWrite{};
		const std::uint64_t serial = nextWrite.fetch_add(1, std::memory_order_relaxed);
		const std::string suffix = std::format(".{}.{}.{}.tmp", GetCurrentProcessId(), GetTickCount64(), serial);
		const std::filesystem::path temporaryPath = BuildTemporaryPath(path, suffix);

		try
		{
			WriteFileBytes(temporaryPath, std::as_bytes(std::span(text)));
			PublishTemporaryFile(temporaryPath, path);
		}
		catch (...)
		{
			CleanupTemporaryFile(temporaryPath);
			throw;
		}
	}

	std::filesystem::path BuildTemporaryPath(const std::filesystem::path& path, std::string_view suffix)
	{
		std::filesystem::path temporaryPath = path;
		temporaryPath += suffix;
		return temporaryPath;
	}

	void PublishTemporaryFile(const std::filesystem::path& temporaryPath, const std::filesystem::path& finalPath)
	{
		if (!MoveFileExW(temporaryPath.c_str(), finalPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		{
			const DWORD error = GetLastError();
			Windows::ThrowError(std::format("Could not publish '{}' as '{}'", Strings::ToNarrow(temporaryPath.native()), Strings::ToNarrow(finalPath.native())), error);
		}
	}

	void CleanupTemporaryFile(const std::filesystem::path& temporaryPath) noexcept
	{
		std::error_code error;
		std::filesystem::remove(temporaryPath, error);
	}
}
