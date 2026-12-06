#include "SparkleLauncher/MaintenanceOperations.h"

#include "ProjectLevelCatalog.h"

#include <set>
#include <system_error>

namespace SparkleLauncher
{
	static void AppendExtractedPack(const ProjectAssetPack& pack, std::vector<MaintenanceCleanPathSpec>& targets)
	{
		std::error_code error;
		if (!pack.extractionPath.empty() && std::filesystem::exists(pack.extractionPath, error) && !error)
		{
			targets.push_back({pack.displayName + " level content", pack.extractionPath, "Extracted level content. The cached source archive is preserved for fast re-sync."});
		}
	}

	std::vector<MaintenanceCleanPathSpec> BuildLevelCleanPaths(const std::filesystem::path& contentRoot, std::string_view levelId)
	{
		const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(contentRoot);
		std::set<std::string, std::less<>> retained;
		if (!levelId.empty())
		{
			for (const ProjectLevelCatalogEntry& level : catalog.levels)
			{
				if (level.bSelected && level.id != levelId)
				{
					retained.insert(level.assetPackId);
				}
			}
		}
		std::vector<MaintenanceCleanPathSpec> targets;
		std::set<std::string, std::less<>> appended;
		for (const ProjectLevelCatalogEntry& level : catalog.levels)
		{
			if (levelId.empty() ? level.bSelected : level.id == levelId)
			{
				const auto pack = catalog.assetPacks.find(level.assetPackId);
				if (pack != catalog.assetPacks.end() && !retained.contains(pack->first) && appended.insert(pack->first).second)
				{
					AppendExtractedPack(pack->second, targets);
				}
			}
		}
		return targets;
	}
}
