#include "ScratchDirectory.h"

#include "Core/Public/Diagnostics/Error.h"

#include <Windows.h>
#include <chrono>
#include <format>

namespace SparkleTools
{
	static bool IsOwnedDirectoryEntry(const std::filesystem::path& path) noexcept
	{
		const auto attributes = GetFileAttributesW(path.c_str());
		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0;
	}

	ScratchDirectory::ScratchDirectory(const std::filesystem::path& parent, std::string_view prefix)
	{
		std::filesystem::create_directories(parent);
		if (!IsOwnedDirectoryEntry(parent))
		{
			throw Diagnostics::Error("Tool scratch storage requires a directory without a reparse point.");
		}
		const auto clock = std::chrono::steady_clock::now().time_since_epoch().count();
		m_path = parent / std::format("{}{:x}-{:x}", prefix, GetCurrentProcessId(), clock);
		if (!std::filesystem::create_directory(m_path))
		{
			throw Diagnostics::Error("Tool scratch storage requires a fresh directory.");
		}
	}

	ScratchDirectory::~ScratchDirectory() noexcept
	{
		if (!m_bCanRemove || !IsOwnedDirectoryEntry(m_path))
		{
			return;
		}
		try
		{
			for (const auto& entry : std::filesystem::recursive_directory_iterator(m_path))
			{
				if (!IsOwnedDirectoryEntry(entry.path()))
				{
					return;
				}
			}
			std::error_code error;
			std::filesystem::remove_all(m_path, error);
		}
		catch (...)
		{
			// Leave inaccessible staging available for inspection.
		}
	}

	void ScratchDirectory::Settle(bool bChildSettled) noexcept
	{
		m_bCanRemove = bChildSettled;
	}
}
