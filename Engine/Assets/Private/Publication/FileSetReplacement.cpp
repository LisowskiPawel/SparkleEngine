#include "Publication/FileSetReplacement.h"
#include "Publication/FileSetCoordination.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <format>
#include <utility>

namespace Files
{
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

	FileSetReplacement ReserveFileSetPath(const FilePublication& file, std::span<const std::filesystem::path> roots, std::unordered_set<std::wstring>& reservedPaths)
	{
		if (file.StagedPath.empty() || file.PublishedPath.empty())
		{
			throw Diagnostics::Error("Publication paths must not be empty.");
		}
		FileSetReplacement replacement;
		// Staging can replace the leaf. Anchor its location without following the old leaf.
		const auto staging = std::filesystem::absolute(file.StagedPath);
		replacement.File = {Paths::Normalize(staging.parent_path()) / staging.filename(), Paths::Normalize(file.PublishedPath)};
		replacement.BackupPath = BuildTemporaryPath(replacement.File.PublishedPath, ".previous-generation");
		const std::array paths{&replacement.File.StagedPath, &replacement.File.PublishedPath, &replacement.BackupPath};
		std::array<std::wstring, paths.size()> keys;
		for (std::size_t index = 0; index < paths.size(); ++index)
		{
			const auto& path = *paths[index];
			const auto contained = [&](const auto& root)
			{
				const auto relative = Paths::TryMakeRelativeUnderRoot(path, root);
				return relative && *relative != ".";
			};
			if (std::ranges::none_of(roots, contained))
			{
				throw Diagnostics::Error(std::format("Publication path '{}' escapes its output directories.", Strings::ToNarrow(path.native())));
			}
			auto& key = keys[index];
			key = Paths::MakePathKey(path);
			const auto preceding = std::span(keys).first(index);
			const bool bAlreadyReserved = reservedPaths.contains(key) || std::ranges::find(preceding, key) != preceding.end();
			if (bAlreadyReserved || std::filesystem::path(key).filename().native().starts_with(L".publication-"))
			{
				throw Diagnostics::Error("Publication paths overlap inputs, outputs or coordination files.");
			}
		}
		for (auto& key : keys)
		{
			reservedPaths.insert(std::move(key));
		}
		return replacement;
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
			replacement.bHasPrevious = std::filesystem::is_regular_file(previous);
			if (!replacement.bHasPrevious && previous.type() != std::filesystem::file_type::not_found)
			{
				throw Diagnostics::Error("Publication destination is not a regular file.");
			}
			const auto backup = std::filesystem::symlink_status(replacement.BackupPath, error);
			if (backup.type() != std::filesystem::file_type::not_found)
			{
				throw Diagnostics::Error("Publication has an orphaned backup. Clean generated output and cook again.");
			}
		}
	}

	void ReplaceFileSet(std::span<FileSetReplacement> replacements)
	{
		for (FileSetReplacement& replacement : replacements)
		{
			if (replacement.bHasPrevious)
			{
				MovePublishedFile(replacement.File.PublishedPath, replacement.BackupPath);
				replacement.CurrentProgress = FileSetReplacement::Progress::BackedUp;
			}
			MovePublishedFile(replacement.File.StagedPath, replacement.File.PublishedPath);
			replacement.CurrentProgress = FileSetReplacement::Progress::Installed;
		}
	}

	void DiscardFileSetBackups(std::span<const FileSetReplacement> replacements)
	{
		for (const FileSetReplacement& replacement : replacements)
		{
			if (replacement.bHasPrevious)
			{
				RemovePublicationFile(replacement.BackupPath);
			}
		}
	}

	void RollbackFileSet(std::span<const FileSetReplacement> replacements)
	{
		for (auto replacement = replacements.rbegin(); replacement != replacements.rend(); ++replacement)
		{
			const bool bStarted = replacement->CurrentProgress != FileSetReplacement::Progress::Untouched;
			if (bStarted && replacement->bHasPrevious)
			{
				MovePublishedFile(replacement->BackupPath, replacement->File.PublishedPath);
			}
			else if (replacement->CurrentProgress == FileSetReplacement::Progress::Installed)
			{
				RemovePublicationFile(replacement->File.PublishedPath);
			}
			// A locked staging file must not prevent restoring earlier outputs.
			CleanupTemporaryFile(replacement->File.StagedPath);
		}
	}
}
