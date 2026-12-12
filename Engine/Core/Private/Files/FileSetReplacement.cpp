#include "PCH.h"

#include "Files/FileSetReplacement.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Files/FileSetCommit.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>

#include <algorithm>
#include <format>
#include <unordered_set>

namespace Files
{
	static void RemovePublicationFile(const std::filesystem::path& path)
	{
		std::error_code error;
		std::filesystem::remove(path, error);
		if (error)
		{
			const std::string message = std::format("Could not remove publication file '{}': {}", Strings::ToNarrow(path.native()), error.message());
			throw Diagnostics::Error(message);
		}
	}

	static void MovePublishedFile(const std::filesystem::path& source, const std::filesystem::path& destination)
	{
		if (!MoveFileExW(source.c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING))
		{
			const DWORD moveError = GetLastError();
			const auto destinationText = Strings::ToNarrow(destination.native());
			const auto sourceText = Strings::ToNarrow(source.native());
			const std::string message = std::format("Could not replace publication file '{}' with '{}': {}", destinationText, sourceText, moveError);
			throw Diagnostics::Error(message);
		}
	}

	std::vector<FileSetReplacement> AdmitFileSetPaths(std::span<const FilePublication> files, std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs)
	{
		std::unordered_set<std::wstring> paths;
		for (const auto& input : protectedInputs)
		{
			paths.insert(Paths::MakePathKey(input));
		}

		std::vector<FileSetReplacement> replacements;
		replacements.reserve(files.size());
		for (const FilePublication& file : files)
		{
			const bool bHasStagedPath = !file.StagedPath.empty();
			const bool bHasPublishedPath = !file.PublishedPath.empty();
			if (!bHasStagedPath || !bHasPublishedPath)
			{
				throw Diagnostics::Error("Publication paths must not be empty.");
			}
			auto& replacement = replacements.emplace_back();
			// Staging can replace the leaf. Anchor its location without following the old leaf.
			const auto staging = std::filesystem::absolute(file.StagedPath);
			replacement.File = {Paths::Normalize(staging.parent_path()) / staging.filename(), Paths::Normalize(file.PublishedPath)};
			replacement.BackupPath = BuildTemporaryPath(replacement.File.PublishedPath, ".previous-generation");
			for (const auto* path : {&replacement.File.StagedPath, &replacement.File.PublishedPath, &replacement.BackupPath})
			{
				const auto contained = [&](const auto& root)
				{
					const auto relative = Paths::TryMakeRelativeUnderRoot(*path, root);
					return relative && *relative != ".";
				};
				if (std::none_of(roots.begin(), roots.end(), contained))
				{
					throw Diagnostics::Error(std::format("Publication path '{}' escapes its output directories.", Strings::ToNarrow(path->native())));
				}
				const auto key = Paths::MakePathKey(*path);
				const bool bCoordinationFile = std::filesystem::path(key).filename().native().starts_with(L".publication-");
				const bool bUniquePath = !bCoordinationFile && paths.insert(key).second;
				if (!bUniquePath)
				{
					throw Diagnostics::Error("Publication paths overlap inputs, outputs or coordination files.");
				}
			}
		}
		return replacements;
	}

	void RequirePublicationInputs(std::span<FileSetReplacement> replacements)
	{
		for (auto& replacement : replacements)
		{
			std::error_code error;
			if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(replacement.File.StagedPath, error)))
			{
				throw Diagnostics::Error("Publication staging input is missing or is not a regular file.");
			}
			const auto previous = std::filesystem::symlink_status(replacement.File.PublishedPath, error);
			replacement.bHasPrevious = std::filesystem::exists(previous);
			const bool bDestinationKnown = std::filesystem::status_known(previous);
			const bool bDestinationSupported = !replacement.bHasPrevious || std::filesystem::is_regular_file(previous);
			if (!bDestinationKnown || !bDestinationSupported)
			{
				throw Diagnostics::Error("Publication destination is not a regular file.");
			}
			const auto backup = std::filesystem::symlink_status(replacement.BackupPath, error);
			const bool bBackupKnown = std::filesystem::status_known(backup);
			const bool bBackupExists = std::filesystem::exists(backup);
			if (!bBackupKnown || bBackupExists)
			{
				throw Diagnostics::Error("Publication has an orphaned backup. Clean generated output and cook again.");
			}
		}
	}

	void ReplaceFileSet(std::span<FileSetReplacement> replacements, FileSetCommit* commit)
	{
		for (FileSetReplacement& replacement : replacements)
		{
			const bool bCanceled = commit && commit->IsCanceled();
			if (bCanceled)
			{
				throw Diagnostics::Error("Cook canceled during publication.");
			}
			if (replacement.bHasPrevious)
			{
				MovePublishedFile(replacement.File.PublishedPath, replacement.BackupPath);
				replacement.bPreserved = true;
			}
			MovePublishedFile(replacement.File.StagedPath, replacement.File.PublishedPath);
			replacement.bPublished = true;
		}
	}

	void DiscardFileSetBackups(std::span<const FileSetReplacement> replacements)
	{
		for (const FileSetReplacement& replacement : replacements)
		{
			if (replacement.bPreserved)
			{
				RemovePublicationFile(replacement.BackupPath);
			}
		}
	}

	void RollbackFileSet(std::span<const FileSetReplacement> replacements)
	{
		for (auto replacement = replacements.rbegin(); replacement != replacements.rend(); ++replacement)
		{
			if (replacement->bPreserved)
			{
				MovePublishedFile(replacement->BackupPath, replacement->File.PublishedPath);
			}
			else if (replacement->bPublished)
			{
				RemovePublicationFile(replacement->File.PublishedPath);
			}
			// A locked staging file must not prevent restoring earlier outputs.
			CleanupTemporaryFile(replacement->File.StagedPath);
		}
	}

}
