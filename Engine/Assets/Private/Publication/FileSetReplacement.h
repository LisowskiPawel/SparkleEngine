#pragma once

#include "Assets/Public/Publication/FileSetPublication.h"

#include <cstdint>
#include <unordered_set>

namespace Files
{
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

	FileSetReplacement ReserveFileSetPath(const FilePublication& file, std::span<const std::filesystem::path> roots, std::unordered_set<std::wstring>& reservedPaths);
	void RequirePublicationInputs(std::span<FileSetReplacement> replacements);
	void ReplaceFileSet(std::span<FileSetReplacement> replacements);
	void DiscardFileSetBackups(std::span<const FileSetReplacement> replacements);
	void RollbackFileSet(std::span<const FileSetReplacement> replacements);
}
