#include "Assets/Public/Publication/FileSetPublication.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Publication/FileSetReplacement.h"
#include "Publication/PublicationDirectory.h"

#include <algorithm>
#include <format>
#include <ranges>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Files
{
	struct FileSetPublisher::Implementation final
	{
		void ReservePath(const std::filesystem::path& path);
		const FilePublication& Reserve(const FilePublication& file, bool bOwnsStaging);
		void ReplaceFiles();
		void RestoreFiles(const std::exception& failure);

		std::vector<PublicationDirectory> Directories;
		std::vector<FileSetReplacement> Replacements;
		std::unordered_set<std::wstring> ReservedPaths;
		bool bFinished = false;
	};

	void FileSetPublisher::Implementation::ReservePath(const std::filesystem::path& path)
	{
		if (std::ranges::none_of(Directories, [&path](const PublicationDirectory& directory) { return directory.Contains(path); }))
		{
			throw Diagnostics::Error(std::format("Publication path '{}' escapes its output directories.", Strings::ToNarrow(path.native())));
		}

		auto key = Paths::MakePathKey(path);
		const bool bCoordinationFile = std::filesystem::path(key).filename().native().starts_with(L".publication-");
		if (bCoordinationFile || !ReservedPaths.insert(std::move(key)).second)
		{
			throw Diagnostics::Error("Publication paths overlap inputs, outputs or coordination files.");
		}
	}

	const FilePublication& FileSetPublisher::Implementation::Reserve(const FilePublication& file, bool bOwnsStaging)
	{
		if (bFinished)
		{
			throw Diagnostics::Error("Publication already finished.");
		}

		FileSetReplacement replacement(file, bOwnsStaging);
		ReservePath(replacement.GetFile().StagedPath);
		ReservePath(replacement.GetFile().PublishedPath);
		ReservePath(replacement.GetBackupPath());
		return Replacements.emplace_back(std::move(replacement)).GetFile();
	}

	void FileSetPublisher::Implementation::ReplaceFiles()
	{
		std::ranges::for_each(Directories, &PublicationDirectory::MarkIncomplete);
		std::ranges::for_each(Replacements, &FileSetReplacement::Install);
	}

	void FileSetPublisher::Implementation::RestoreFiles(const std::exception& failure)
	{
		try
		{
			std::ranges::for_each(Replacements | std::views::reverse, &FileSetReplacement::Rollback);
			std::ranges::for_each(Directories, &PublicationDirectory::ClearMarker);
		}
		catch (const std::exception& rollback)
		{
			throw Diagnostics::Error(std::format("{} Rollback failed: {} Clean generated output and cook again.", failure.what(), rollback.what()));
		}
	}

	FileSetPublisher::FileSetPublisher(std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs) :
		m_implementation(std::make_unique<Implementation>())
	{
		std::unordered_set<std::wstring> rootKeys;
		for (const auto& root : roots)
		{
			if (rootKeys.insert(Paths::MakePathKey(root)).second)
			{
				m_implementation->Directories.emplace_back(root, PublicationAccess::Write);
			}
		}
		for (const auto& input : protectedInputs)
		{
			m_implementation->ReservedPaths.insert(Paths::MakePathKey(input));
		}
	}

	FileSetPublisher::~FileSetPublisher()
	{
		std::ranges::for_each(m_implementation->Replacements, &FileSetReplacement::CleanupOwnedStaging);
	}

	FilePublication FileSetPublisher::StageFile(const std::filesystem::path& output)
	{
		const auto& file = m_implementation->Reserve({BuildTemporaryPath(output, ".cook-generation"), output}, true);
		CleanupTemporaryFile(file.StagedPath);
		return file;
	}

	FilePublication FileSetPublisher::ReservePreparedFile(const FilePublication& file)
	{
		return m_implementation->Reserve(file, false);
	}

	std::size_t FileSetPublisher::GetStagedFileCount() const noexcept
	{
		return m_implementation->Replacements.size();
	}

	const FilePublication& FileSetPublisher::GetStagedFile(std::size_t index) const
	{
		return m_implementation->Replacements.at(index).GetFile();
	}

	void FileSetPublisher::Publish()
	{
		auto& publisher = *m_implementation;
		if (std::exchange(publisher.bFinished, true))
		{
			throw Diagnostics::Error("Publication already finished.");
		}
		if (publisher.Replacements.empty())
		{
			return;
		}

		std::ranges::for_each(publisher.Replacements, &FileSetReplacement::RequireInputs);
		try
		{
			publisher.ReplaceFiles();
		}
		catch (const std::exception& error)
		{
			publisher.RestoreFiles(error);
			throw;
		}

		// The new set is complete. A failure here leaves the marker, which rejects readers of a mixed directory.
		std::ranges::for_each(publisher.Replacements, &FileSetReplacement::DiscardBackup);
		std::ranges::for_each(publisher.Directories, &PublicationDirectory::ClearMarker);
		publisher.Replacements.clear();
	}
}
