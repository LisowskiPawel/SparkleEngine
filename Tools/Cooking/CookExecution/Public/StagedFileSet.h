// Replaces a set of files as a unit, so readers see either the old set or the new one.

#pragma once

#include "Core/Public/Files/DirectoryLock.h"

#include <filesystem>
#include <span>
#include <string>
#include <unordered_set>
#include <vector>

namespace SparkleTools
{
	struct StagedFile final
	{
		std::filesystem::path StagedPath;
		std::filesystem::path FinalPath;
	};

	class StagedFileSet final
	{
	public:
		// Keeps readers and other writers out of the output directories for the lifetime of the set.
		explicit StagedFileSet(std::span<const std::filesystem::path> directories);
		~StagedFileSet();

		StagedFileSet(const StagedFileSet&) = delete;
		StagedFileSet& operator=(const StagedFileSet&) = delete;

		// Returns where to write the new content of an output. Uncommitted staged files are removed with the set.
		StagedFile StageFile(const std::filesystem::path& output);

		// In staging order.
		std::span<const StagedFile> GetFiles() const noexcept { return m_files; }

		void Commit();

	private:
		std::vector<Files::DirectoryLock> m_directories;
		std::vector<StagedFile> m_files;
		std::unordered_set<std::wstring> m_outputs;
	};
}
