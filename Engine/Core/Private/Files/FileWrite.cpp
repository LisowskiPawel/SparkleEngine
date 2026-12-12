#include "PCH.h"

#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>

#include <algorithm>
#include <format>
#include <fstream>
#include <limits>
#include <memory>

namespace Files
{
	bool TryWriteNewFileDurable(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		constexpr std::size_t maximumChunkBytes = 16u * 1024u * 1024u;
		const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
		if (file == INVALID_HANDLE_VALUE)
		{
			outErrorMessage = "Cannot create durable output file.";
			return false;
		}
		std::size_t offset = 0;
		bool bSuccess = true;
		while (offset < bytes.size())
		{
			const std::size_t remainingBytes = bytes.size() - offset;
			const DWORD count = static_cast<DWORD>(std::min(remainingBytes, maximumChunkBytes));
			DWORD written = 0;
			const bool bChunkWritten = WriteFile(file, bytes.data() + offset, count, &written, nullptr) != FALSE;
			const bool bFullChunk = written == count;
			if (!bChunkWritten || !bFullChunk)
			{
				bSuccess = false;
				break;
			}
			offset += written;
		}
		if (bSuccess)
		{
			bSuccess = FlushFileBuffers(file) != FALSE;
		}
		const bool bClosed = CloseHandle(file) != FALSE;
		if (!bSuccess || !bClosed)
		{
			outErrorMessage = "Durable output did not finish writing, flushing and closing.";
			return false;
		}
		outErrorMessage.clear();
		return true;
	}

	static bool TryOpenOutput(const std::filesystem::path& path, std::ios::openmode mode, std::ofstream& output, std::string& outErrorMessage)
	{
		std::error_code errorCode;
		const auto parentDirectory = path.parent_path();
		if (!parentDirectory.empty())
		{
			std::filesystem::create_directories(parentDirectory, errorCode);
			if (errorCode)
			{
				outErrorMessage = std::format("Failed to create directories for '{}': {}", Strings::ToNarrow(path.native()), errorCode.message());
				return false;
			}
		}

		output.open(path, mode | std::ios::trunc);
		if (!output)
		{
			outErrorMessage = std::format("Failed to open '{}' for writing", Strings::ToNarrow(path.native()));
			return false;
		}

		outErrorMessage.clear();
		return true;
	}

	bool TryWriteAllBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		if (bytes.size() > static_cast<std::size_t>((std::numeric_limits<std::streamsize>::max)()))
		{
			outErrorMessage = "Binary payload exceeds the output stream size limit.";
			return false;
		}
		std::ofstream output;
		if (!TryOpenBinaryOutput(path, output, outErrorMessage))
		{
			return false;
		}
		if (!bytes.empty())
		{
			const auto* contents = reinterpret_cast<const char*>(bytes.data());
			const auto byteCount = static_cast<std::streamsize>(bytes.size());
			output.write(contents, byteCount);
			if (!output)
			{
				outErrorMessage = std::format("Failed to write '{}'", Strings::ToNarrow(path.native()));
				return false;
			}
		}

		return TryCloseOutput(output, path, outErrorMessage);
	}

	bool TryWriteAllBytesAtomic(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		const std::filesystem::path temporaryPath = BuildTemporaryPath(path);
		CleanupTemporaryFile(temporaryPath);
		const bool bTemporaryFileWritten = TryWriteAllBytes(temporaryPath, bytes, outErrorMessage);
		const bool bFilePublished = bTemporaryFileWritten && TryFinalizeTemporaryFile(temporaryPath, path, outErrorMessage);

		if (!bFilePublished)
		{
			CleanupTemporaryFile(temporaryPath);
			return false;
		}
		return true;
	}

	bool TryWriteAllText(const std::filesystem::path& path, std::string_view text, std::string& outErrorMessage)
	{
		const auto bytes = std::as_bytes(std::span(text));
		return TryWriteAllBytes(path, bytes, outErrorMessage);
	}

	bool TryWriteAllTextAtomic(const std::filesystem::path& path, std::string_view text, std::string& outErrorMessage)
	{
		const auto bytes = std::as_bytes(std::span(text));
		return TryWriteAllBytesAtomic(path, bytes, outErrorMessage);
	}

	bool TryReplaceTextAtomic(const std::filesystem::path& path, std::string_view text, std::stop_token cancellation, std::string& outErrorMessage)
	{
		const auto lockPath = BuildTemporaryPath(path, ".save-lock");
		const HANDLE file = CreateFileW(lockPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
		if (file == INVALID_HANDLE_VALUE)
		{
			outErrorMessage = "Could not acquire the source document for saving.";
			return false;
		}
		const std::unique_ptr<void, decltype(&CloseHandle)> ownership(file, CloseHandle);
		const auto temporaryPath = BuildTemporaryPath(path);
		CleanupTemporaryFile(temporaryPath);
		const auto bytes = std::as_bytes(std::span(text));
		const bool bWritten = TryWriteNewFileDurable(temporaryPath, bytes, outErrorMessage);
		const bool bCanceled = cancellation.stop_requested();
		if (bWritten && bCanceled)
		{
			outErrorMessage = "Document save cancelled before publication.";
		}
		else if (bWritten)
		{
			if (ReplaceFileW(path.c_str(), temporaryPath.c_str(), nullptr, 0, nullptr, nullptr))
			{
				return true;
			}
			outErrorMessage = "Could not replace the source document.";
		}
		CleanupTemporaryFile(temporaryPath);
		return false;
	}

	bool TryOpenBinaryOutput(const std::filesystem::path& path, std::ofstream& output, std::string& outErrorMessage)
	{
		return TryOpenOutput(path, std::ios::binary, output, outErrorMessage);
	}

	bool TryOpenTextOutput(const std::filesystem::path& path, std::ofstream& output, std::string& outErrorMessage)
	{
		return TryOpenOutput(path, static_cast<std::ios::openmode>(0), output, outErrorMessage);
	}

	bool TryCloseOutput(std::ofstream& output, const std::filesystem::path& path, std::string& outErrorMessage)
	{
		output.close();
		if (!output.fail())
		{
			outErrorMessage.clear();
			return true;
		}

		outErrorMessage = std::format("Failed to finalize output '{}'", Strings::ToNarrow(path.native()));
		return false;
	}
}
