#include "Publication/FileSetReplacement.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Files
{
	FileSetReplacement::FileSetReplacement(const FilePublication& file, bool bOwnsStaging) :
		m_bOwnsStaging(bOwnsStaging)
	{
		if (file.StagedPath.empty() || file.PublishedPath.empty())
		{
			throw Diagnostics::Error("Publication paths must not be empty.");
		}

		// Staging can replace the leaf. Anchor its location without following the old leaf.
		const auto staging = std::filesystem::absolute(file.StagedPath);
		m_file = {Paths::Normalize(staging.parent_path()) / staging.filename(), Paths::Normalize(file.PublishedPath)};
		m_backupPath = BuildTemporaryPath(m_file.PublishedPath, ".previous-generation");
	}

	void FileSetReplacement::RequireInputs()
	{
		const auto previous = std::filesystem::symlink_status(m_file.PublishedPath);
		m_bHasPrevious = std::filesystem::is_regular_file(previous);
		if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(m_file.StagedPath)))
		{
			throw Diagnostics::Error("Publication staging input is missing or is not a regular file.");
		}
		if (!m_bHasPrevious && std::filesystem::exists(previous))
		{
			throw Diagnostics::Error("Publication destination is not a regular file.");
		}
		if (std::filesystem::exists(std::filesystem::symlink_status(m_backupPath)))
		{
			throw Diagnostics::Error("Publication has an orphaned backup. Clean generated output and cook again.");
		}
	}

	void FileSetReplacement::Install()
	{
		if (m_bHasPrevious)
		{
			PublishTemporaryFile(m_file.PublishedPath, m_backupPath);
			m_progress = Progress::BackedUp;
		}
		PublishTemporaryFile(m_file.StagedPath, m_file.PublishedPath);
		m_progress = Progress::Installed;
	}

	void FileSetReplacement::DiscardBackup() const
	{
		if (m_bHasPrevious)
		{
			std::filesystem::remove(m_backupPath);
		}
	}

	void FileSetReplacement::Rollback() const
	{
		if (m_bHasPrevious && m_progress != Progress::Untouched)
		{
			PublishTemporaryFile(m_backupPath, m_file.PublishedPath);
		}
		else if (m_progress == Progress::Installed)
		{
			std::filesystem::remove(m_file.PublishedPath);
		}
		// A locked staging file must not prevent restoring earlier outputs.
		CleanupTemporaryFile(m_file.StagedPath);
	}

	void FileSetReplacement::CleanupOwnedStaging() const noexcept
	{
		if (m_bOwnsStaging)
		{
			CleanupTemporaryFile(m_file.StagedPath);
		}
	}
}
