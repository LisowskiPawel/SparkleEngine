// Coordinates processes that read and replace the files of one directory.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <filesystem>
#include <memory>

namespace Files
{
	enum class DirectoryLockAccess : std::uint8_t
	{
		Read,
		Write
	};

	struct DirectoryLockRelease final
	{
		SPARKLE_CORE_API void operator()(void* lock) const noexcept;
	};

	// A marker left by an interrupted writer rejects later owners.
	class SPARKLE_CORE_API DirectoryLock final
	{
	public:
		DirectoryLock(const std::filesystem::path& root, DirectoryLockAccess access);

		bool Contains(const std::filesystem::path& path) const;
		void MarkIncomplete() const;
		void ClearMarker() const;

	private:
		std::filesystem::path m_root;
		std::unique_ptr<void, DirectoryLockRelease> m_lock;
	};
}
