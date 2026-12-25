// Replaces one final file with its staged file and can restore the previous one.

#pragma once

#include "Core/Public/Files/StagedFileSet.h"

#include <cstdint>

namespace Files
{
	// The previous file stays restorable until its backup is discarded.
	class StagedFileReplacement final
	{
	public:
		StagedFileReplacement(const StagedFile& file, bool bOwnsStaging);

		const StagedFile& GetFile() const noexcept { return m_file; }

		const std::filesystem::path& GetBackupPath() const noexcept { return m_backupPath; }

		void RequireInputs();
		void Install();
		void DiscardBackup() const;
		void Rollback() const;
		void CleanupOwnedStaging() const noexcept;

	private:
		enum class Progress : std::uint8_t
		{
			Untouched,
			BackedUp,
			Installed
		};

		StagedFile m_file;
		std::filesystem::path m_backupPath;
		bool m_bOwnsStaging = false;
		bool m_bHasPrevious = false;
		Progress m_progress = Progress::Untouched;
	};
}
