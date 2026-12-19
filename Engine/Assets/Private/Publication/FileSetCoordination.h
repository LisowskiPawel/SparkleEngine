#pragma once

#include <Windows.h>

#include <filesystem>
#include <memory>
#include <span>
#include <vector>

namespace Files
{
	struct ClosePublicationLock final
	{
		void operator()(HANDLE handle) const noexcept;
	};

	using PublicationLock = std::unique_ptr<void, ClosePublicationLock>;

	std::vector<std::filesystem::path> PublicationRoots(std::span<const std::filesystem::path> roots);
	PublicationLock AcquirePublicationLock(const std::filesystem::path& root, bool bWriting);
	void MarkPublicationsIncomplete(std::span<const std::filesystem::path> roots);
	void ClearPublicationMarkers(std::span<const std::filesystem::path> roots);
	void RemovePublicationFile(const std::filesystem::path& path);
}
