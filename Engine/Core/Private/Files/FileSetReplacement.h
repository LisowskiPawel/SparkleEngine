#pragma once

#include "Core/Public/Files/FileSetPublication.h"

#include <vector>

namespace Files
{
	struct FileSetReplacement final
	{
		FilePublication File;
		std::filesystem::path BackupPath;
		bool bHasPrevious = false;
		bool bPreserved = false;
		bool bPublished = false;
	};

	std::vector<FileSetReplacement> AdmitFileSetPaths(std::span<const FilePublication> files, std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs);
	void RequirePublicationInputs(std::span<FileSetReplacement> replacements);
	void ReplaceFileSet(std::span<FileSetReplacement> replacements, FileSetCommit* commit);
	void DiscardFileSetBackups(std::span<const FileSetReplacement> replacements);
	void RollbackFileSet(std::span<const FileSetReplacement> replacements);
}
