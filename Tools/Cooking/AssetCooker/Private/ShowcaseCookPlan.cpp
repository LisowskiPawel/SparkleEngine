// Decides which Showcase scenes one cook run covers.

#include "ShowcaseCookPlan.h"

#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolSupport/Public/ProjectLevelCatalog.h"

#include <format>
#include <unordered_set>
#include <utility>

// The source identity names the cooked meshes and materials of a scene, whatever the format of its source.
static std::string BuildSourceId(const std::filesystem::path& sceneSourcePath)
{
	const std::filesystem::path meshRoot = Filesystem::GetProjectPath() / "Assets" / "Meshes";
	std::optional<std::filesystem::path> relative = Paths::TryMakeRelativeUnderRoot(sceneSourcePath, meshRoot);
	if (!relative)
	{
		throw Diagnostics::Error(std::format("Scene source must remain under Assets/Meshes: '{}'.", sceneSourcePath.string()));
	}
	relative->replace_extension();
	return relative->generic_string();
}

ShowcaseCookPlan BuildShowcaseCookPlan()
{
	const std::filesystem::path& projectRoot = Filesystem::GetProjectPath();
	const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(projectRoot);
	ShowcaseCookPlan plan{.catalogPath = projectRoot / kProjectLevelCatalogFile};
	std::unordered_set<std::wstring> cookedNames;
	for (const ProjectLevelCatalogEntry& level : catalog.levels)
	{
		if (!level.bSelected)
		{
			continue;
		}
		if (const std::optional<std::filesystem::path> missing = catalog.FindMissingSource(level))
		{
			throw Diagnostics::Error(std::format("Level '{}' is missing required source input '{}'.", level.id, missing->string()));
		}

		std::filesystem::path sceneAsset = LevelParsing::ReadLevelDescription(level.sourcePath).sceneAsset;
		if (sceneAsset.empty() != level.sceneSourcePath.empty())
		{
			throw Diagnostics::Error(std::format("Level '{}' must declare both a scene asset and a scene source, or omit both.", level.id));
		}
		if (sceneAsset.empty())
		{
			continue;
		}

		std::string sourceId = BuildSourceId(level.sceneSourcePath);
		const bool bNewScene = cookedNames.insert(Paths::MakePathKey("Scenes" / sceneAsset)).second;
		const bool bNewSource = cookedNames.insert(Paths::MakePathKey("Sources" / std::filesystem::path(sourceId))).second;
		if (!bNewScene || !bNewSource)
		{
			throw Diagnostics::Error(std::format("Level '{}' cooks to the same files as another selected level.", level.id));
		}
		plan.scenes.emplace_back(std::move(sourceId), level.sceneSourcePath, std::move(sceneAsset), level.sourcePath, level.requiredAnimation);
	}
	return plan;
}
