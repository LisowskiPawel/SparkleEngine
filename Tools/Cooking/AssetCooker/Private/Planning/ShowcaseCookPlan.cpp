#include "ShowcaseCookPlan.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "ProjectLevelCatalog.h"

#include <format>
#include <unordered_set>
#include <utility>

ShowcaseCookPlan BuildShowcaseCookPlan(const std::filesystem::path& projectRoot, std::uint64_t observedBefore)
{
	ShowcaseCookPlan plan{.projectRoot = projectRoot, .observedBefore = observedBefore};
	const auto meshRoot = Paths::Normalize(projectRoot / "Assets" / "Meshes");
	std::unordered_set<std::wstring> sourceIds;
	std::unordered_set<std::wstring> sceneAssets;
	const std::filesystem::path catalogPath[]{projectRoot / "Levels.catalog"};
	plan.inputs = ObserveCookFiles(catalogPath, observedBefore);
	const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(projectRoot);
	for (const ProjectLevelCatalogEntry& level : catalog.levels)
	{
		if (!level.bSelected)
		{
			continue;
		}
		if (const auto missing = catalog.FindMissingAssetPackInput(level.assetPackId))
		{
			throw Diagnostics::Error(std::format("Level '{}' is missing required source input '{}'.", level.id, missing->string()));
		}
		const std::filesystem::path levelPath[]{level.sourcePath};
		plan.inputs.merge(ObserveCookFiles(levelPath, observedBefore));
		auto description = LevelParsing::ReadLevelDescription(level.sourcePath);
		if (description.sceneAsset.empty() != level.sceneSourcePath.empty())
		{
			throw Diagnostics::Error(std::format("Level '{}' must declare both a scene asset and a scene source, or omit both.", level.id));
		}
		if (description.sceneAsset.empty())
		{
			continue;
		}
		if (!sceneAssets.insert(Paths::MakePathKey(description.sceneAsset)).second)
		{
			throw Diagnostics::Error(std::format("Level '{}' repeats a selected scene asset.", level.id));
		}
		auto sourceIdPath = Paths::TryMakeRelativeUnderRoot(level.sceneSourcePath, meshRoot);
		if (!sourceIdPath)
		{
			throw Diagnostics::Error(std::format("Scene source must remain under Assets/Meshes: '{}'.", level.sceneSourcePath.string()));
		}
		const bool bCesiumMan = Strings::EqualsIgnoreCase(sourceIdPath->generic_string(), "CesiumMan/CesiumMan.gltf");
		sourceIdPath->replace_extension();
		if (!sourceIds.insert(Paths::MakePathKey(meshRoot / *sourceIdPath)).second)
		{
			throw Diagnostics::Error(std::format("Scene sources share cooked identity '{}'.", sourceIdPath->generic_string()));
		}
		auto& entry = plan.sceneEntries.emplace_back(sourceIdPath->generic_string(), level.sceneSourcePath, std::move(description.sceneAsset), level.sourcePath);
		if (bCesiumMan)
		{
			entry.requiredAnimation = RequiredSourceAnimation{.sourceIndex = 0, .name = {}, .channelCount = 57};
		}
	}
	if (!CookInputsCurrent(plan.inputs))
	{
		throw Diagnostics::Error("Showcase level inputs changed during planning.");
	}
	return plan;
}
