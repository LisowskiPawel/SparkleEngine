#pragma once

#include "Assets/Public/Publication/FileSetPublication.h"

#include <cstdint>
#include <unordered_set>

namespace Files
{
	struct LockedPublication;

	struct FileSetReplacement final
	{
		enum class Progress : std::uint8_t
		{
			Untouched,
			BackedUp,
			Installed
		};

		FilePublication File;
		std::filesystem::path BackupPath;
		bool bOwnsStaging = false;
		bool bHasPrevious = false;
		Progress CurrentProgress = Progress::Untouched;
	};

	bool IsPublicationMember(const std::filesystem::path& path, const std::filesystem::path& root);
	FileSetReplacement ReserveFileSetPath(const FilePublication& file, std::span<const LockedPublication> publications, std::unordered_set<std::wstring>& reservedPaths);
	void RequirePublicationInputs(std::span<FileSetReplacement> replacements);
	void ReplaceFileSet(std::span<FileSetReplacement> replacements);
	void DiscardFileSetBackups(std::span<const FileSetReplacement> replacements);
	void RollbackFileSet(std::span<const FileSetReplacement> replacements);
}
