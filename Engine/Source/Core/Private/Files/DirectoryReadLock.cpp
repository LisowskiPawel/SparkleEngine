// Gives a reader a consistent view of a directory that another process may replace.

#include "Core/Public/Files/DirectoryReadLock.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/DirectoryLock.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>

namespace Files
{
	DirectoryReadLock::DirectoryReadLock(const std::filesystem::path& root, std::stop_token stop) :
		m_directory(std::make_unique<DirectoryLock>(root, DirectoryLockAccess::Read)),
		m_stop(stop)
	{
	}

	DirectoryReadLock::~DirectoryReadLock() = default;

	bool DirectoryReadLock::Contains(const std::filesystem::path& path) const
	{
		return m_directory->Contains(path);
	}

	MappedFile DirectoryReadLock::Map(const std::filesystem::path& path) const
	{
		if (m_stop.stop_requested())
		{
			throw Diagnostics::Error("File read cancelled.");
		}
		if (!Contains(path))
		{
			const auto& nativePath = path.native();
			const std::string pathText = Strings::ToNarrow(nativePath);
			const std::string message = std::format("File '{}' is outside its locked directory.", pathText);
			throw Diagnostics::Error(message);
		}

		return MappedFile(path);
	}
}
