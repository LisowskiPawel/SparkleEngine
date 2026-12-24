#pragma once

#include <Windows.h>

#include <cstdint>
#include <filesystem>
#include <memory>

namespace Files
{
	enum class PublicationAccess : std::uint8_t
	{
		Read,
		Write
	};

	// Owns the cross-process lock of one output directory. A marker left by an interrupted writer rejects later owners.
	class PublicationDirectory final
	{
	public:
		PublicationDirectory(const std::filesystem::path& root, PublicationAccess access);

		const std::filesystem::path& GetRoot() const noexcept { return m_root; }

		bool Contains(const std::filesystem::path& path) const;
		void MarkIncomplete() const;
		void ClearMarker() const;

	private:
		std::filesystem::path m_root;
		std::unique_ptr<void, decltype(&CloseHandle)> m_lock;
	};
}
