#include "Levels/AssetPackSyncPlanner.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ProjectLevelCatalog.h"

#include <algorithm>
#include <system_error>
#include <utility>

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
		if (pack != catalog.assetPacks.end())
		{
			const auto& entry = pack->second;
			if (const auto missing = entry.FindMissingInput())
			{
				if (entry.sourceUrl.empty())
				{
					std::string reason = "Obtain asset pack '" + entry.displayName + "' manually. Missing input: " + missing->string();
					if (!entry.sourcePageUrl.empty())
					{
						reason += "\nSource: " + entry.sourcePageUrl;
					}
					return {.Blocker = std::move(reason)};
				}
				result.Pack = &entry;
			}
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

	void RequireLevelSourceInputs(const ProjectLevelCatalog& catalog, std::span<const std::string> levelIds)
	{
		for (const auto& id : levelIds)
		{
			const auto level = std::ranges::find(catalog.levels, id, &ProjectLevelCatalogEntry::id);
			if (level == catalog.levels.end())
			{
				throw Diagnostics::Error("Level '" + id + "' is no longer in Levels.catalog.");
			}
			if (const auto missing = catalog.FindMissingLevelSourceInput(*level))
			{
				throw Diagnostics::Error("Level '" + id + "' is missing required source input: " + missing->string());
			}
		}
	}
}
