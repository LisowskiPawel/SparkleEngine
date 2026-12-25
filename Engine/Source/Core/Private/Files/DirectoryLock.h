// Owns the cross-process lock of one output directory and its interrupted-write marker.

#pragma once

#include <Windows.h>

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

	// A marker left by an interrupted writer rejects later owners.
	class DirectoryLock final
	{
	public:
		DirectoryLock(const std::filesystem::path& root, DirectoryLockAccess access);

		const std::filesystem::path& GetRoot() const noexcept { return m_root; }

		bool Contains(const std::filesystem::path& path) const;
		void MarkIncomplete() const;
		void ClearMarker() const;

	private:
		std::filesystem::path m_root;
		std::unique_ptr<void, decltype(&CloseHandle)> m_lock;
	};
}
