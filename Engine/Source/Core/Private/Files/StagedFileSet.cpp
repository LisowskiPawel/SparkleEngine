// Replaces a set of files as a unit, so readers see either the old set or the new one.

#include "Core/Public/Files/StagedFileSet.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Files/DirectoryLock.h"
#include "Files/StagedFileReplacement.h"

#include <algorithm>
#include <format>
#include <ranges>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Files
{
	struct StagedFileSetState final
	{
		void ReservePath(const std::filesystem::path& path);
		const StagedFile& Reserve(const StagedFile& file, bool bOwnsStaging);
		void ReplaceFiles();
		void RestoreFiles(const std::exception& failure);

		std::vector<DirectoryLock> Directories;
		std::vector<StagedFileReplacement> Replacements;
		std::unordered_set<std::wstring> ReservedPaths;
		bool bFinished = false;
	};

	void StagedFileSetState::ReservePath(const std::filesystem::path& path)
	{
		if (std::ranges::none_of(Directories, [&path](const DirectoryLock& directory) { return directory.Contains(path); }))
		{
			throw Diagnostics::Error(std::format("Staged file path '{}' escapes its output directories.", Strings::ToNarrow(path.native())));
		}

		auto key = Paths::MakePathKey(path);
		const bool bCoordinationFile = std::filesystem::path(key).filename().native().starts_with(L".publication-");
		if (bCoordinationFile || !ReservedPaths.insert(std::move(key)).second)
		{
			throw Diagnostics::Error("Staged file paths overlap inputs, outputs or coordination files.");
		}
	}

	const StagedFile& StagedFileSetState::Reserve(const StagedFile& file, bool bOwnsStaging)
	{
		if (bFinished)
		{
			throw Diagnostics::Error("Staged file set is already committed.");
		}

		StagedFileReplacement replacement(file, bOwnsStaging);
		ReservePath(replacement.GetFile().StagedPath);
		ReservePath(replacement.GetFile().FinalPath);
		ReservePath(replacement.GetBackupPath());
		return Replacements.emplace_back(std::move(replacement)).GetFile();
	}

	void StagedFileSetState::ReplaceFiles()
	{
		std::ranges::for_each(Directories, &DirectoryLock::MarkIncomplete);
		std::ranges::for_each(Replacements, &StagedFileReplacement::Install);
	}

	void StagedFileSetState::RestoreFiles(const std::exception& failure)
	{
		try
		{
			std::ranges::for_each(Replacements | std::views::reverse, &StagedFileReplacement::Rollback);
			std::ranges::for_each(Directories, &DirectoryLock::ClearMarker);
		}
		catch (const std::exception& rollback)
		{
			throw Diagnostics::Error(std::format("{} Rollback failed: {} Clean generated output and cook again.", failure.what(), rollback.what()));
		}
	}

	StagedFileSet::StagedFileSet(std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs) :
	    m_state(std::make_unique<StagedFileSetState>())
	{
		std::unordered_set<std::wstring> rootKeys;
		for (const auto& root : roots)
		{
			if (rootKeys.insert(Paths::MakePathKey(root)).second)
			{
				m_state->Directories.emplace_back(root, DirectoryLockAccess::Write);
			}
		}
		for (const auto& input : protectedInputs)
		{
			m_state->ReservedPaths.insert(Paths::MakePathKey(input));
		}
	}

	StagedFileSet::~StagedFileSet()
	{
		std::ranges::for_each(m_state->Replacements, &StagedFileReplacement::CleanupOwnedStaging);
	}

	StagedFile StagedFileSet::StageFile(const std::filesystem::path& output)
	{
		const auto stagedPath = BuildTemporaryPath(output, ".cook-generation");
		const auto& file = m_state->Reserve({stagedPath, output}, true);
		CleanupTemporaryFile(file.StagedPath);
		return file;
	}

	StagedFile StagedFileSet::AddStagedFile(const StagedFile& file)
	{
		return m_state->Reserve(file, false);
	}

	std::size_t StagedFileSet::GetFileCount() const noexcept
	{
		return m_state->Replacements.size();
	}

	const StagedFile& StagedFileSet::GetFile(std::size_t index) const
	{
		return m_state->Replacements.at(index).GetFile();
	}

	void StagedFileSet::Commit()
	{
		auto& state = *m_state;
		if (std::exchange(state.bFinished, true))
		{
			throw Diagnostics::Error("Staged file set is already committed.");
		}
		if (state.Replacements.empty())
		{
			return;
		}

		std::ranges::for_each(state.Replacements, &StagedFileReplacement::RequireInputs);
		try
		{
			state.ReplaceFiles();
		}
		catch (const std::exception& error)
		{
			state.RestoreFiles(error);
			throw;
		}

		// The new set is complete. A failure here leaves the marker, which rejects readers of a mixed directory.
		std::ranges::for_each(state.Replacements, &StagedFileReplacement::DiscardBackup);
		std::ranges::for_each(state.Directories, &DirectoryLock::ClearMarker);
		state.Replacements.clear();
	}
}
