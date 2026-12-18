#pragma once

#include "Core/Public/Files/FileSetPublication.h"

#include <cstdint>
#include <vector>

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
		bool bHasPrevious = false;
		Progress CurrentProgress = Progress::Untouched;
	};

	std::vector<FileSetReplacement> AdmitFileSetPaths(std::span<const FilePublication> files, std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs);
	void RequirePublicationInputs(std::span<FileSetReplacement> replacements);
	void ReplaceFileSet(std::span<FileSetReplacement> replacements, FileSetCommit* commit);
	void DiscardFileSetBackups(std::span<const FileSetReplacement> replacements);
	void RollbackFileSet(std::span<const FileSetReplacement> replacements);
}
