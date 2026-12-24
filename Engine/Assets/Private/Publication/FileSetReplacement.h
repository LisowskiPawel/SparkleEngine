#pragma once

#include "Assets/Public/Publication/FileSetPublication.h"

#include <cstdint>

namespace Files
{
	// Replaces one published file and can restore the previous one until its backup is discarded.
	class FileSetReplacement final
	{
	public:
		FileSetReplacement(const FilePublication& file, bool bOwnsStaging);

		const FilePublication& GetFile() const noexcept { return m_file; }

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

		FilePublication m_file;
		std::filesystem::path m_backupPath;
		bool m_bOwnsStaging = false;
		bool m_bHasPrevious = false;
		Progress m_progress = Progress::Untouched;
	};
}
