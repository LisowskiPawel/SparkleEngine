// Gives a reader a consistent view of a directory that another process may replace.

#pragma once

#include "Core/Public/CoreAPI.h"
#include "Core/Public/Files/MappedFile.h"

#include <filesystem>
#include <memory>
#include <stop_token>

namespace Files
{
	class DirectoryLock;

	class SPARKLE_CORE_API DirectoryReadLock final
	{
	public:
		explicit DirectoryReadLock(const std::filesystem::path& root, std::stop_token stop = {});
		~DirectoryReadLock();

		DirectoryReadLock(const DirectoryReadLock&) = delete;
		DirectoryReadLock& operator=(const DirectoryReadLock&) = delete;

		bool Contains(const std::filesystem::path& path) const;
		MappedFile Map(const std::filesystem::path& path) const;

	private:
		std::unique_ptr<DirectoryLock> m_directory;
		std::stop_token m_stop;
	};
}
