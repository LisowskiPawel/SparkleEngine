// Decides what a level still has to download before it can be cooked, and acquires it.

#pragma once

#include <filesystem>
#include <stop_token>
#include <string>

struct ProjectAssetPack;
struct ProjectLevelCatalog;
struct ProjectLevelCatalogEntry;

namespace SparkleLauncher
{
	inline constexpr const char* kAssetSyncScript = "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake";

	struct LevelAcquisition final
	{
		const ProjectAssetPack* Pack = nullptr;
		std::string Blocker;
	};

	// The pack pointer borrows the validated catalog.
	LevelAcquisition PlanLevelAcquisition(const ProjectLevelCatalog& catalog, const ProjectLevelCatalogEntry& level);
	void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop);
}
