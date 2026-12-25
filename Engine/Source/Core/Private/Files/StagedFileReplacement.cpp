// Replaces one final file with its staged file and can restore the previous one.

#include "Files/StagedFileReplacement.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Files
{
	StagedFileReplacement::StagedFileReplacement(const StagedFile& file, bool bOwnsStaging) :
	    m_bOwnsStaging(bOwnsStaging)
	{
		if (file.StagedPath.empty() || file.FinalPath.empty())
		{
			throw Diagnostics::Error("Staged and final file paths must not be empty.");
		}

		// Staging can replace the leaf. Anchor its location without following the old leaf.
		const auto staging = std::filesystem::absolute(file.StagedPath);
		m_file = {Paths::Normalize(staging.parent_path()) / staging.filename(), Paths::Normalize(file.FinalPath)};
		m_backupPath = BuildTemporaryPath(m_file.FinalPath, ".previous-generation");
	}

	void StagedFileReplacement::RequireInputs()
	{
		const auto previous = std::filesystem::symlink_status(m_file.FinalPath);
		m_bHasPrevious = std::filesystem::is_regular_file(previous);
		if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(m_file.StagedPath)))
		{
			throw Diagnostics::Error("Staged file is missing or is not a regular file.");
		}
		if (!m_bHasPrevious && std::filesystem::exists(previous))
		{
			throw Diagnostics::Error("Final path of a staged file is not a regular file.");
		}
		if (std::filesystem::exists(std::filesystem::symlink_status(m_backupPath)))
		{
			throw Diagnostics::Error("Staged file has an orphaned backup. Clean generated output and cook again.");
		}
	}

	void StagedFileReplacement::Install()
	{
		if (m_bHasPrevious)
		{
			PublishTemporaryFile(m_file.FinalPath, m_backupPath);
			m_progress = Progress::BackedUp;
		}
		PublishTemporaryFile(m_file.StagedPath, m_file.FinalPath);
		m_progress = Progress::Installed;
	}

	void StagedFileReplacement::DiscardBackup() const
	{
		if (m_bHasPrevious)
		{
			std::filesystem::remove(m_backupPath);
		}
	}

	void StagedFileReplacement::Rollback() const
	{
		if (m_bHasPrevious && m_progress != Progress::Untouched)
		{
			PublishTemporaryFile(m_backupPath, m_file.FinalPath);
		}
		else if (m_progress == Progress::Installed)
		{
			std::filesystem::remove(m_file.FinalPath);
		}
		// A locked staging file must not prevent restoring earlier outputs.
		CleanupTemporaryFile(m_file.StagedPath);
	}

	void StagedFileReplacement::CleanupOwnedStaging() const noexcept
	{
		if (m_bOwnsStaging)
		{
			CleanupTemporaryFile(m_file.StagedPath);
		}
	}
}
