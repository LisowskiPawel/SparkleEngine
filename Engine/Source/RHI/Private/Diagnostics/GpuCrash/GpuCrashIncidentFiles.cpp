// Writes the files and the manifest of a GPU crash incident to disk.

#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <format>

using Files::FileWriteMode;

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrashFiles, "RHI.GpuCrash.Files");

static void CheckDirectoryPath(const std::filesystem::path& directory)
{
	const bool bIsAbsolute = directory.is_absolute();
	if (!bIsAbsolute)
	{
		throw Diagnostics::Error("GPU crash storage requires an absolute product user-state path.");
	}

	std::filesystem::path current = directory.root_path();
	for (const auto& component : directory.relative_path())
	{
		current /= component;
		auto* const currentText = current.c_str();
		const DWORD attributes = GetFileAttributesW(currentText);
		const bool bAttributesMatches = attributes == INVALID_FILE_ATTRIBUTES;
		if (bAttributesMatches)
		{
			const DWORD errorCode = GetLastError();
			const bool bMissing = errorCode == ERROR_FILE_NOT_FOUND || errorCode == ERROR_PATH_NOT_FOUND;
			if (!bMissing)
			{
				throw Diagnostics::Error("Cannot inspect GPU crash storage.");
			}

			continue;
		}

		const bool bReparsePoint = (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
		const bool bDirectory = (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		const bool bInvalidDirectory = bReparsePoint || !bDirectory;
		if (bInvalidDirectory)
		{
			throw Diagnostics::Error("GPU crash storage cannot traverse a reparse point or a non-directory.");
		}
	}
}

void GpuCrashIncidentSink::ReserveSlot(const std::filesystem::path& root)
{
	CheckDirectoryPath(root);
	std::filesystem::create_directories(root);
	CheckDirectoryPath(root);

	for (unsigned index = 0; index < 4; ++index)
	{
		const std::string slotName = std::format("slot-{}.partial", index);
		const auto slot = root / slotName;
		auto* const slotText = slot.c_str();
		const bool bCreateDirectoryW = static_cast<bool>(CreateDirectoryW(slotText, nullptr));
		if (bCreateDirectoryW)
		{
			m_directory = slot;
			return;
		}

		const bool bGetLastErrorDiffers = GetLastError() != ERROR_ALREADY_EXISTS;
		if (bGetLastErrorDiffers)
		{
			throw Diagnostics::Error("Cannot reserve private GPU crash storage.");
		}
	}

	throw Diagnostics::Error("All four GPU crash slots are occupied; remove an unwanted incident explicitly.");
}

void GpuCrashIncidentSink::WritePayload(const Payload& payload) noexcept
{
	try
	{
		const auto path = m_directory / payload.FileName;
		CheckDirectoryPath(m_directory);

		const bool bExists = std::filesystem::exists(path);
		if (bExists)
		{
			const auto expected = Hash::Sha256Hex(payload.Bytes);
			const bool bSha256HexDiffers = Hash::Sha256Hex(path) != expected;
			if (bSha256HexDiffers)
			{
				MarkIncomplete();
			}

			return;
		}

		constexpr auto maximumBytes = 960u * 1024u * 1024u;
		const bool bArchiveFull = m_fileCount == 65'534 || payload.Bytes.size() > maximumBytes - m_writtenBytes;
		if (bArchiveFull)
		{
			MarkIncomplete();
			return;
		}

		// Charge the attempted write. An interrupted write can leave a partial file.
		++m_fileCount;
		m_writtenBytes += payload.Bytes.size();
		Files::WriteFileBytes(path, payload.Bytes, FileWriteMode::CreateDurable);
		m_bHasDump |= payload.FileName == "crash.nv-gpudmp";
	}
	catch (const std::exception& error)
	{
		MarkIncomplete();
		SPDLOG_LOGGER_ERROR(LogGpuCrashFiles, "Cannot write GPU crash artifact: {}", error.what());
	}
}

void GpuCrashIncidentSink::WriteManifest(const CollectionResult& result) noexcept
{
	try
	{
		const bool bDumpComplete = result.bSdkFinished && m_bHasDump;
		const bool bCollected = bDumpComplete && !m_bIncomplete.load(std::memory_order_relaxed);
		const auto* state = result.bTimedOut ? "Timed out" : (bCollected ? "Collected" : "Partial");
		const nlohmann::json manifest{
			{"incidentId", m_identity},
			{"state", state},
			{"childPid", GetCurrentProcessId()},
			{"candidate", m_candidate},
			{"nativeFailure", result.NativeFailure},
			{"sdkFinished", result.bSdkFinished},
			{"timedOut", result.bTimedOut}};

		CheckDirectoryPath(m_directory);
		const auto manifestText = manifest.dump();
		Files::WriteFileTextAtomic(m_directory / "incident.json", manifestText);

		const auto& nativeDirectory = m_directory.native();
		const std::string directoryText = Strings::ToNarrow(nativeDirectory);
		SPDLOG_LOGGER_INFO(LogGpuCrashFiles, "GPU crash artifacts ({}) saved to {}", state, directoryText);
	}
	catch (const std::exception& error)
	{
		SPDLOG_LOGGER_ERROR(LogGpuCrashFiles, "Cannot write GPU crash manifest: {}", error.what());
	}
}

void GpuCrashIncidentSink::RemoveUnusedSlot() noexcept
{
	// An unused slot is empty. A foreign file or a partial write keeps the directory intact.
	const bool bDirectoryEmpty = m_directory.empty();
	if (!bDirectoryEmpty)
	{
		auto* const directoryText = m_directory.c_str();
		RemoveDirectoryW(directoryText);
	}
}
