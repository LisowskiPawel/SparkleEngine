#include "PCH.h"

#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <atomic>
#include <format>

namespace Files
{
	static bool TryWriteFile(const std::filesystem::path& path, std::span<const std::byte> bytes, FileWriteMode mode, std::string& outErrorMessage)
	{
		try
		{
			BinaryFileWriter writer(path, mode);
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

	bool TryWriteAllBytes(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		return TryWriteFile(path, bytes, FileWriteMode::Replace, outErrorMessage);
	}

	bool TryWriteNewFileDurable(const std::filesystem::path& path, std::span<const std::byte> bytes, std::string& outErrorMessage)
	{
		return TryWriteFile(path, bytes, FileWriteMode::CreateDurable, outErrorMessage);
	}

	bool TryWriteAllTextAtomic(const std::filesystem::path& path, std::string_view text, std::string& outErrorMessage)
	{
		static std::atomic_uint64_t nextWrite{};
		const auto serial = nextWrite.fetch_add(1, std::memory_order_relaxed);
		const auto suffix = std::format(".{}.{}.{}.tmp", GetCurrentProcessId(), GetTickCount64(), serial);
		const auto temporaryPath = BuildTemporaryPath(path, suffix);
		const bool bTemporaryFileWritten = TryWriteAllText(temporaryPath, text, outErrorMessage);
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
}
