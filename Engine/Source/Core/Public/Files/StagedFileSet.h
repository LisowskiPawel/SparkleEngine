// Replaces a set of files as a unit, so readers see either the old set or the new one.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <filesystem>
#include <memory>
#include <span>

namespace Files
{
	struct StagedFileSetState;

	struct StagedFile final
	{
		std::filesystem::path StagedPath;
		std::filesystem::path FinalPath;
	};

	class SPARKLE_CORE_API StagedFileSet final
	{
	public:
		// Locks the output directories for writing. Interrupted output requires clean/regenerate; no journal replay.
		explicit StagedFileSet(std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs = {});
		~StagedFileSet();

		StagedFileSet(const StagedFileSet&) = delete;
		StagedFileSet& operator=(const StagedFileSet&) = delete;

		StagedFile StageFile(const std::filesystem::path& output);
		// Adds a file another producer writes. That producer owns its staged file until it settles.
		StagedFile AddStagedFile(const StagedFile& file);
		std::size_t GetFileCount() const noexcept;
		// Staging order is stable. Borrowed paths must be consumed before another file is added or Commit.
		const StagedFile& GetFile(std::size_t index) const;
		void Commit();

	private:
		std::unique_ptr<StagedFileSetState> m_state;
	};
}
