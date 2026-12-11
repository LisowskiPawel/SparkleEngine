#include "SparkleLauncher/MaintenanceOperations.h"

#include "ProjectLevelCatalog.h"

#include <set>
#include <system_error>

namespace SparkleLauncher
{
	static void AppendExtractedPack(const ProjectAssetPack& pack, std::vector<MaintenanceCleanStep>& targets)
	{
		std::error_code error;
		if (!pack.extractionPath.empty() && std::filesystem::exists(pack.extractionPath, error) && !error)
		{
			targets.push_back({"Clean " + pack.displayName + " level content", pack.extractionPath, "Extracted level content. The cached source archive is preserved for fast re-sync.", {}});
		}
	}

	std::vector<MaintenanceCleanStep> BuildLevelCleanPaths(const std::filesystem::path& contentRoot)
	{
		const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(contentRoot);
		std::vector<MaintenanceCleanStep> targets;
		std::set<std::string, std::less<>> appended;
		for (const ProjectLevelCatalogEntry& level : catalog.levels)
		{
			if (level.bSelected)
			{
				const auto pack = catalog.assetPacks.find(level.assetPackId);
				if (pack != catalog.assetPacks.end() && appended.insert(pack->first).second)
				{
					AppendExtractedPack(pack->second, targets);
				}
			}
		}
		return targets;
	}
}
