#include "Levels/AssetPackSyncPlanner.h"

#include "Core/Public/Paths/PathUtils.h"
#include "ProjectLevelCatalog.h"

#include <system_error>

namespace SparkleLauncher
{
	LevelAcquisition PlanLevelAcquisition(const ProjectLevelCatalog& catalog, const ProjectLevelCatalogEntry& level)
	{
		std::error_code error;
		if (!std::filesystem::is_regular_file(level.sourcePath, error))
		{
			return {.Blocker = "Level definition is missing: " + level.sourcePath.string()};
		}

		LevelAcquisition result;
		const auto pack = catalog.assetPacks.find(level.assetPackId);
		if (pack != catalog.assetPacks.end() && pack->second.FindMissingInput())
		{
			result.Pack = &pack->second;
		}

		const auto& source = level.sceneSourcePath;
		const bool bSourceMissing = !source.empty() && !std::filesystem::is_regular_file(source, error);
		const bool bPackCanSupplySource = bSourceMissing && result.Pack != nullptr;
		if (bSourceMissing && (!bPackCanSupplySource || !Paths::IsUnderRoot(source, result.Pack->extractionPath)))
		{
			return {.Blocker = "Scene source is missing: " + source.string()};
		}
		return result;
	}
}
