#pragma once

#include "Windows/WindowsHandle.h"

#include <filesystem>
#include <span>
#include <vector>

namespace Files
{
	std::vector<std::filesystem::path> PublicationRoots(std::span<const std::filesystem::path> roots);
	Windows::Handle AcquirePublicationLock(const std::filesystem::path& root, bool bWriting);
	void MarkPublicationsIncomplete(std::span<const std::filesystem::path> roots);
	void ClearPublicationMarkers(std::span<const std::filesystem::path> roots);
	void RemovePublicationFile(const std::filesystem::path& path);
}
