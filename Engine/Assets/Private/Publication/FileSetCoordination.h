#pragma once

#include <Windows.h>

#include <filesystem>
#include <memory>
#include <span>
#include <cstdint>

namespace Files
{
	using PublicationLock = std::unique_ptr<void, decltype(&CloseHandle)>;

	enum class PublicationAccess : std::uint8_t
	{
		Read,
		Write
	};

	struct LockedPublication final
	{
		LockedPublication(std::filesystem::path root, PublicationAccess access);

		std::filesystem::path Root;
		PublicationLock Lock;
	};

	std::filesystem::path ResolvePublicationRoot(const std::filesystem::path& root);
	void MarkPublicationsIncomplete(std::span<const LockedPublication> publications);
	void ClearPublicationMarkers(std::span<const LockedPublication> publications);
	void RemovePublicationFile(const std::filesystem::path& path);
}
