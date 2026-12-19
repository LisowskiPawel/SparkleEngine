#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Diagnostics/Error.h"

#include "Publication/FileSetCoordination.h"
#include "Publication/FileSetReplacement.h"

#include <cstdint>
#include <exception>
#include <format>
#include <memory>
#include <vector>

namespace Files
{
	struct FileSetPublisher::Implementation final
	{
		explicit Implementation(std::span<const std::filesystem::path> roots) :
		    Roots(PublicationRoots(roots))
		{
			Locks.reserve(Roots.size());
			for (const auto& root : Roots)
			{
				Locks.push_back(AcquirePublicationLock(root, true));
			}
		}

		std::vector<std::filesystem::path> Roots;
		std::vector<PublicationLock> Locks;
		std::vector<FileSetReplacement> Replacements;

		enum class Phase : std::uint8_t
		{
			Acquired,
			Admitted,
			Finished
		};

		Phase CurrentPhase = Phase::Acquired;
	};

	FileSetPublisher::FileSetPublisher(std::span<const std::filesystem::path> roots) :
	    m_implementation(std::make_unique<Implementation>(roots))
	{
	}

	FileSetPublisher::~FileSetPublisher() = default;

	void FileSetPublisher::Admit(std::span<const FilePublication> files, std::span<const std::filesystem::path> protectedInputs)
	{
		auto& publisher = *m_implementation;
		if (publisher.CurrentPhase != Implementation::Phase::Acquired)
		{
			throw Diagnostics::Error("Publication already has an admitted file set.");
		}
		publisher.Replacements = AdmitFileSetPaths(files, publisher.Roots, protectedInputs);
		publisher.CurrentPhase = Implementation::Phase::Admitted;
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
		if (publisher.CurrentPhase != Implementation::Phase::Admitted)
		{
			throw Diagnostics::Error("Publication needs an unconsumed file set.");
		}
		publisher.CurrentPhase = Implementation::Phase::Finished;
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
		}
		catch (const std::exception& error)
		{
			throw Diagnostics::Error(std::format("{} Clean generated output and cook again.", error.what()));
		}
	}
}
