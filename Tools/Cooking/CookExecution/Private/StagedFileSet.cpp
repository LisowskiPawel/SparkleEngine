// Replaces a set of files as a unit, so readers see either the old set or the new one.

#include "CookExecution/Public/StagedFileSet.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <unordered_set>

using Files::DirectoryLock;
using Files::DirectoryLockAccess;

namespace SparkleTools
{
	static std::filesystem::path BackUpOriginal(const StagedFile& file)
	{
		const bool bExists = std::filesystem::exists(file.FinalPath);
		if (!bExists)
		{
			return {};
		}

		auto backup = Files::BuildTemporaryPath(file.FinalPath, ".old");
		Files::MoveReplacing(file.FinalPath, backup);
		return backup;
	}

	static void RestoreOriginal(const StagedFile& file, const std::filesystem::path& backup)
	{
		const bool bBackupEmpty = backup.empty();
		if (bBackupEmpty)
		{
			std::filesystem::remove(file.FinalPath);
		}
		else
		{
			Files::MoveReplacing(backup, file.FinalPath);
		}
	}

	StagedFileSet::StagedFileSet(std::span<const std::filesystem::path> directories)
	{
		std::unordered_set<std::wstring> lockedDirectories;
		for (const std::filesystem::path& directory : directories)
		{
			const auto directoryKey = Paths::MakePathKey(directory);
			const bool bInsert = static_cast<bool>(lockedDirectories.insert(directoryKey).second);
			if (bInsert)
			{
				m_directories.emplace_back(directory, DirectoryLockAccess::Write);
			}
		}
	}

	StagedFileSet::~StagedFileSet()
	{
		for (const StagedFile& file : m_files)
		{
			Files::CleanupTemporaryFile(file.StagedPath);
		}
	}

	StagedFile StagedFileSet::StageFile(const std::filesystem::path& output)
	{
		const bool bInsideOutput = std::ranges::any_of(
			m_directories,
			[&output](const DirectoryLock& directory)
			{
				const bool bContainsEntry = directory.Contains(output);
				return bContainsEntry;
			});

		bool bRepeated = false;
		if (bInsideOutput)
		{
			const auto outputKey = Paths::MakePathKey(output);
			bRepeated = !m_outputs.insert(outputKey).second;
		}

		const bool bInvalidOutput = !bInsideOutput || bRepeated;
		if (bInvalidOutput)
		{
			const auto& nativeOutput = output.native();
			const std::string outputText = Strings::ToNarrow(nativeOutput);
			const std::string message = std::format("Output '{}' is {}.", outputText, bRepeated ? "produced twice" : "outside its output directories");
			throw Diagnostics::Error(message);
		}

		const std::filesystem::path stagedPath = Files::BuildTemporaryPath(output, ".new");
		auto stageFile = m_files.emplace_back(stagedPath, output);
		return stageFile;
	}

	void StagedFileSet::Commit()
	{
		const bool bFilesEmpty = m_files.empty();
		if (bFilesEmpty)
		{
			return;
		}

		// Record only attempted replacements. Later files must survive an earlier failure untouched.
		std::vector<std::filesystem::path> backups;
		const auto fileCount = m_files.size();
		backups.reserve(fileCount);

		std::ranges::for_each(m_directories, &DirectoryLock::MarkIncomplete);

		try
		{
			for (const StagedFile& file : m_files)
			{
				auto originalBackup = BackUpOriginal(file);
				backups.push_back(std::move(originalBackup));
				Files::MoveReplacing(file.StagedPath, file.FinalPath);
			}
		}
		catch (...)
		{
			// A failed restore leaves the marker so readers reject the mixed directory.
			for (std::size_t index = 0; index < backups.size(); ++index)
			{
				RestoreOriginal(m_files[index], backups[index]);
			}

			std::ranges::for_each(m_directories, &DirectoryLock::ClearMarker);
			throw;
		}

		for (const auto& backup : backups)
		{
			const bool bBackupEmpty = backup.empty();
			if (!bBackupEmpty)
			{
				std::filesystem::remove(backup);
			}
		}

		std::ranges::for_each(m_directories, &DirectoryLock::ClearMarker);
		m_files.clear();
		m_outputs.clear();
	}
}
