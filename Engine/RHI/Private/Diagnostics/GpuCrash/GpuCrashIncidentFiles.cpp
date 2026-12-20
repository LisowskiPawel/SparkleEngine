#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/FileHash.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrashFiles, "RHI.GpuCrash.Files");

static void CheckDirectoryPath(const std::filesystem::path& directory)
{
	if (!directory.is_absolute())
	{
		throw Diagnostics::Error("GPU crash storage requires an absolute product user-state path.");
	}

	std::filesystem::path current = directory.root_path();
	for (const auto& component : directory.relative_path())
	{
		current /= component;
		const DWORD attributes = GetFileAttributesW(current.c_str());
		if (attributes == INVALID_FILE_ATTRIBUTES)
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
		if (bReparsePoint || !bDirectory)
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
		if (CreateDirectoryW(slot.c_str(), nullptr))
		{
			m_directory = slot;
			return;
		}
		if (GetLastError() != ERROR_ALREADY_EXISTS)
		{
			throw Diagnostics::Error("Cannot reserve private GPU crash storage.");
		}
	}
	throw Diagnostics::Error("All four GPU crash slots are occupied; remove an unwanted incident explicitly.");
}

void GpuCrashIncidentSink::WritePayload(const Payload& payload) noexcept
try
{
	const auto path = m_directory / payload.FileName;
	CheckDirectoryPath(m_directory);
	std::string error;
	if (std::filesystem::exists(path))
	{
		std::string expected;
		Hash::Sha256Digest existing;
		const bool bIncomingHashed = Hash::TrySha256Hex(payload.Bytes, expected, error);
		const bool bExistingHashed = bIncomingHashed && Hash::TrySha256File(path, existing, error);
		if (!bExistingHashed || Hash::Sha256ToHex(existing) != expected)
		{
			MarkIncomplete();
		}
		return;
	}

	constexpr auto maximumBytes = 960u * 1024u * 1024u;
	if (m_fileCount == 65'534 || payload.Bytes.size() > maximumBytes - m_writtenBytes)
	{
		MarkIncomplete();
		return;
	}

	// Charge the attempted write. An interrupted write can leave a partial file.
	++m_fileCount;
	m_writtenBytes += payload.Bytes.size();
	if (!Files::TryWriteNewFileDurable(path, payload.Bytes, error))
	{
		throw Diagnostics::Error(error);
	}
	m_bHasDump |= payload.FileName == "crash.nv-gpudmp";
}
catch (const std::exception& error)
{
	MarkIncomplete();
	SPDLOG_LOGGER_ERROR(LogGpuCrashFiles.GetLogger(), "Cannot write GPU crash artifact: {}", error.what());
}

void GpuCrashIncidentSink::PublishIncident(const CollectionResult& result) noexcept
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
	std::string error;
	if (!Files::TryWriteAllTextAtomic(m_directory / "incident.json", manifest.dump(), error))
	{
		throw Diagnostics::Error(error);
	}
	SPDLOG_LOGGER_INFO(LogGpuCrashFiles.GetLogger(), "GPU crash artifacts ({}) saved to {}", state, Strings::ToNarrow(m_directory.native()));
}

catch (const std::exception& error)
{
	SPDLOG_LOGGER_ERROR(LogGpuCrashFiles.GetLogger(), "Cannot publish GPU crash manifest: {}", error.what());
}

void GpuCrashIncidentSink::RemoveUnusedSlot() noexcept
{
	// An unused slot is empty. A foreign file or a partial write keeps the directory intact.
	if (!m_directory.empty())
	{
		RemoveDirectoryW(m_directory.c_str());
	}
}
