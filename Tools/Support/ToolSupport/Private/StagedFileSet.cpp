// Replaces a set of files as a unit, so readers see either the old set or the new one.

#include "ToolSupport/Public/StagedFileSet.h"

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
	static std::filesystem::path BuildBackupPath(const StagedFile& file)
	{
		return Files::BuildTemporaryPath(file.FinalPath, ".old");
	}

	static void ReplaceFile(const StagedFile& file)
	{
		if (std::filesystem::exists(file.FinalPath))
		{
			const std::filesystem::path backup = BuildBackupPath(file);
			Files::MoveReplacing(file.FinalPath, backup);
		}
		Files::MoveReplacing(file.StagedPath, file.FinalPath);
	}

	// The files on disk tell how far the replacement got: a backup exists, or a new file left its staged path.
	static void RestoreFile(const StagedFile& file)
	{
		const std::filesystem::path backup = BuildBackupPath(file);
		if (std::filesystem::exists(backup))
		{
			Files::MoveReplacing(backup, file.FinalPath);
		}
		else if (!std::filesystem::exists(file.StagedPath))
		{
			std::filesystem::remove(file.FinalPath);
		}
	}

	StagedFileSet::StagedFileSet(std::span<const std::filesystem::path> directories)
	{
		std::unordered_set<std::wstring> lockedDirectories;
		for (const std::filesystem::path& directory : directories)
		{
			if (lockedDirectories.insert(Paths::MakePathKey(directory)).second)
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
		const bool bInsideOutput = std::ranges::any_of(m_directories, [&output](const DirectoryLock& directory) { return directory.Contains(output); });
		const bool bRepeated = std::ranges::any_of(m_files, [&output](const StagedFile& file) { return file.FinalPath.native() == output.native(); });
		if (!bInsideOutput || bRepeated)
		{
			throw Diagnostics::Error(std::format("Output '{}' is {}.", Strings::ToNarrow(output.native()), bRepeated ? "produced twice" : "outside its output directories"));
		}

		const std::filesystem::path stagedPath = Files::BuildTemporaryPath(output, ".new");
		return m_files.emplace_back(stagedPath, output);
	}

	void StagedFileSet::Commit()
	{
		if (m_files.empty())
		{
			return;
		}

		std::ranges::for_each(m_directories, &DirectoryLock::MarkIncomplete);
		try
		{
			std::ranges::for_each(m_files, ReplaceFile);
		}
		catch (...)
		{
			// A failure while restoring leaves the marker, which rejects readers of a mixed directory.
			std::ranges::for_each(m_files, RestoreFile);
			std::ranges::for_each(m_directories, &DirectoryLock::ClearMarker);
			throw;
		}

		for (const StagedFile& file : m_files)
		{
			const std::filesystem::path backup = BuildBackupPath(file);
			std::filesystem::remove(backup);
		}
		std::ranges::for_each(m_directories, &DirectoryLock::ClearMarker);
		m_files.clear();
	}
}
