#include "PCH.h"

#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Windows/WindowsHandle.h"

#include <algorithm>
#include <atomic>
#include <format>
#include <fstream>

namespace Files
{
	bool TryWriteNewFileDurable(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		constexpr std::size_t maximumChunkBytes = 16u * 1024u * 1024u;
		Windows::Handle file(CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr));
		if (!file)
		{
			outErrorMessage = "Cannot create durable output file.";
			return false;
		}
		while (!bytes.empty())
		{
			const DWORD count = static_cast<DWORD>(std::min(bytes.size(), maximumChunkBytes));
			DWORD written = 0;
			const bool bWritten = WriteFile(file.get(), bytes.data(), count, &written, nullptr) != FALSE;
			if (!bWritten || written != count)
			{
				outErrorMessage = "Could not write durable output.";
				return false;
			}
			bytes = bytes.subspan(count);
		}
		const bool bFlushed = FlushFileBuffers(file.get()) != FALSE;
		const HANDLE output = file.get();
		file.release();
		const bool bClosed = CloseHandle(output) != FALSE;
		if (!bFlushed || !bClosed)
		{
			outErrorMessage = "Could not finalize durable output.";
			return false;
		}
		outErrorMessage.clear();
		return true;
	}

	std::ofstream OpenBinaryOutput(const std::filesystem::path& path)
	{
		std::error_code errorCode;
		const auto parentDirectory = path.parent_path();
		if (!parentDirectory.empty())
		{
			std::filesystem::create_directories(parentDirectory, errorCode);
			if (errorCode)
			{
				throw Diagnostics::Error(std::format("Failed to create directories for '{}': {}", Strings::ToNarrow(path.native()), errorCode.message()));
			}
		}

		std::ofstream output(path, std::ios::binary | std::ios::trunc);
		if (!output)
		{
			throw Diagnostics::Error(std::format("Failed to open '{}' for writing", Strings::ToNarrow(path.native())));
		}

		return output;
	}

	void CloseBinaryOutput(std::ofstream& output, const std::filesystem::path& path)
	{
		output.close();
		if (output.fail())
		{
			throw Diagnostics::Error(std::format("Failed to finalize output '{}'", Strings::ToNarrow(path.native())));
		}
	}

	bool TryWriteAllBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		try
		{
			BinaryFileWriter writer(path);
			writer.WriteBytes(bytes.data(), bytes.size());
			writer.Close();
			outErrorMessage.clear();
			return true;
		}
		catch (const Diagnostics::Error& error)
		{
			outErrorMessage = error.what();
			return false;
		}
	}

	bool TryWriteAllBytesAtomic(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		static std::atomic_uint64_t nextWrite{};
		const auto serial = nextWrite.fetch_add(1, std::memory_order_relaxed);
		const auto suffix = std::format(".{}.{}.{}.tmp", GetCurrentProcessId(), GetTickCount64(), serial);
		const auto temporaryPath = BuildTemporaryPath(path, suffix);
		const bool bTemporaryFileWritten = TryWriteAllBytes(temporaryPath, bytes, outErrorMessage);
		const bool bFilePublished = bTemporaryFileWritten && TryFinalizeTemporaryFile(temporaryPath, path, outErrorMessage);

		if (!bFilePublished)
		{
			CleanupTemporaryFile(temporaryPath);
		}
		return bFilePublished;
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
}
