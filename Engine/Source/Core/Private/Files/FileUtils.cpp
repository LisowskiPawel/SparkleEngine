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
		auto fileText = std::string(bytes.begin(), bytes.end());
		return fileText;
	}

	void WriteFileBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, FileWriteMode mode)
	{
		BinaryFileWriter writer(path, mode);
		auto* const bytesData = bytes.data();
		const auto byteCount = bytes.size();
		writer.WriteBytes(bytesData, byteCount);
		writer.Close();
	}

	void WriteFileTextAtomic(const std::filesystem::path& path, std::string_view text)
	{
		static std::atomic_uint64_t nextWrite{};
		const std::uint64_t serial = nextWrite.fetch_add(1, std::memory_order_relaxed);
		const auto currentProcessId = GetCurrentProcessId();
		const auto tickCount = GetTickCount64();
		const std::string suffix = std::format(".{}.{}.{}.tmp", currentProcessId, tickCount, serial);
		const std::filesystem::path temporaryPath = BuildTemporaryPath(path, suffix);

		try
		{
			WriteFileBytes(temporaryPath, std::as_bytes(std::span(text)));
			MoveReplacing(temporaryPath, path);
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

	void MoveReplacing(const std::filesystem::path& sourcePath, const std::filesystem::path& finalPath)
	{
		const bool bMoveFileExW = MoveFileExW(sourcePath.c_str(), finalPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
		if (!bMoveFileExW)
		{
			const DWORD error = GetLastError();
			const auto& nativeSourcePath = sourcePath.native();
			const std::string sourcePathText = Strings::ToNarrow(nativeSourcePath);
			const auto& nativeFinalPath = finalPath.native();
			const std::string finalPathText = Strings::ToNarrow(nativeFinalPath);
			const std::string operation = std::format("Could not move '{}' over '{}'", sourcePathText, finalPathText);
			Windows::ThrowError(operation, error);
		}
	}

	void CleanupTemporaryFile(const std::filesystem::path& temporaryPath) noexcept
	{
		std::error_code error;
		std::filesystem::remove(temporaryPath, error);
	}
}
