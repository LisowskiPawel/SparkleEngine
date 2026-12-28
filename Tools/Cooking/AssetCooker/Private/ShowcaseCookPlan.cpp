// The cooker consumes installed documents without knowing how Launcher acquired them.

#include "ShowcaseCookPlan.h"

#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"

#include <format>
#include <utility>

ShowcaseCookPlan BuildShowcaseCookPlan()
{
	ShowcaseCookPlan plan;
	const auto projectPath = Filesystem::GetProjectPath();
	for (const auto& path : LevelParsing::ListLevelDocuments(projectPath))
	{
		const auto description = LevelParsing::ReadLevelDescription(path);
		const bool bSceneAssetEmpty = description.SceneAsset.empty();
		if (bSceneAssetEmpty)
		{
			continue;
		}

		const bool bInvalidSceneIdentity = description.SceneAsset != path.stem() || description.Name != path.stem().string();
		if (bInvalidSceneIdentity)
		{
			const auto pathText = path.string();
			const std::string message = std::format("Name and SceneAsset must match the level ID in '{}'.", pathText);
			throw Diagnostics::Error(message);
		}

		ProjectScene scene = ReadProjectScene(path);
		const bool bSourcePathEmpty = scene.SourcePath.empty();
		if (bSourcePathEmpty)
		{
			throw Diagnostics::Error("Missing scene recipe: " + scene.RecipePath.string());
		}

		const bool bIsRegularFile = std::filesystem::is_regular_file(scene.SourcePath);
		if (!bIsRegularFile)
		{
			continue;
		}

		const bool bHasSkyTexture = description.Sky && !description.Sky->Image.TexturePath.empty();
		if (bHasSkyTexture)
		{
			plan.SkySources.try_emplace(description.Sky->Image.TexturePath, path.parent_path() / "Assets");
		}

		plan.Scenes.push_back(std::move(scene));
	}

	return plan;
}
