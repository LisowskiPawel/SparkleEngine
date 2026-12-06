#pragma once

#include <span>
#include <string>

struct ProjectAssetPack;
struct ProjectLevelCatalog;
struct ProjectLevelCatalogEntry;

namespace SparkleLauncher
{
	struct LevelAcquisition final
	{
		const ProjectAssetPack* Pack = nullptr;
		std::string Blocker;
	};

	// The pack pointer borrows the validated catalog.
	LevelAcquisition PlanLevelAcquisition(const ProjectLevelCatalog& catalog, const ProjectLevelCatalogEntry& level);
	void RequireLevelSourceInputs(const ProjectLevelCatalog& catalog, std::span<const std::string> levelIds);
}
