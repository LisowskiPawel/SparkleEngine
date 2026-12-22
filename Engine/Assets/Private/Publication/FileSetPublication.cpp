#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include "Publication/FileSetCoordination.h"
#include "Publication/FileSetReplacement.h"

#include <exception>
#include <format>
#include <memory>
#include <utility>
#include <vector>

namespace Files
{
	struct FileSetPublisher::Implementation final
	{
		explicit Implementation(std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs) :
			Roots(PublicationRoots(roots))
		{
			Locks.reserve(Roots.size());
			for (const auto& root : Roots)
			{
				Locks.push_back(AcquirePublicationLock(root, true));
			}
			for (const auto& input : protectedInputs)
			{
				ReservedPaths.insert(Paths::MakePathKey(input));
			}
		}

		const FilePublication& Reserve(const FilePublication& file, bool bOwnsStaging)
		{
			if (bFinished)
			{
				throw Diagnostics::Error("Publication already finished.");
			}
			auto replacement = ReserveFileSetPath(file, Roots, ReservedPaths);
			replacement.bOwnsStaging = bOwnsStaging;
			Replacements.push_back(std::move(replacement));
			return Replacements.back().File;
		}

		std::vector<std::filesystem::path> Roots;
		std::vector<PublicationLock> Locks;
		std::vector<FileSetReplacement> Replacements;
		std::unordered_set<std::wstring> ReservedPaths;
		bool bFinished = false;
	};

	FileSetPublisher::FileSetPublisher(std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs) :
		m_implementation(std::make_unique<Implementation>(roots, protectedInputs))
	{
	}

	FileSetPublisher::~FileSetPublisher()
	{
		for (const auto& replacement : m_implementation->Replacements)
		{
			if (replacement.bOwnsStaging)
			{
				CleanupTemporaryFile(replacement.File.StagedPath);
			}
		}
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
		return m_implementation->Replacements.at(index).File;
	}

	static void RecoverPublication(std::span<const FileSetReplacement> replacements, std::span<const std::filesystem::path> roots, const std::exception& failure)
	{
		try
		{
			RollbackFileSet(replacements);
			ClearPublicationMarkers(roots);
		}
		catch (const std::exception& rollback)
		{
			throw Diagnostics::Error(std::format("{} Rollback failed: {} Clean generated output and cook again.", failure.what(), rollback.what()));
		}
	}

	void FileSetPublisher::Publish()
	{
		auto& publisher = *m_implementation;
		if (std::exchange(publisher.bFinished, true))
		{
			throw Diagnostics::Error("Publication already finished.");
		}
		auto& replacements = publisher.Replacements;
		const auto markedRoots = replacements.empty() ? std::span<const std::filesystem::path>{} : std::span<const std::filesystem::path>{publisher.Roots};
		RequirePublicationInputs(replacements);

		try
		{
			MarkPublicationsIncomplete(markedRoots);
			ReplaceFileSet(replacements);
		}
		catch (const std::exception& error)
		{
			RecoverPublication(replacements, markedRoots, error);
			throw;
		}

		try
		{
			DiscardFileSetBackups(replacements);
			ClearPublicationMarkers(markedRoots);
			replacements.clear();
		}
		catch (const std::exception& error)
		{
			throw Diagnostics::Error(std::format("{} Clean generated output and cook again.", error.what()));
		}
	}
}
