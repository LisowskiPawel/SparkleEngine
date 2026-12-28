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
	for (const auto& path : LevelParsing::ListLevelDocuments(Filesystem::GetProjectPath()))
	{
		const auto description = LevelParsing::ReadLevelDescription(path);
		if (description.sceneAsset.empty())
		{
			continue;
		}
		if (description.sceneAsset != path.stem() || description.name != path.stem().string())
		{
			throw Diagnostics::Error(std::format("Name and SceneAsset must match the level ID in '{}'.", path.string()));
		}
		ProjectScene scene = ReadProjectScene(path);
		if (scene.sourcePath.empty())
		{
			throw Diagnostics::Error("Missing scene recipe: " + scene.recipePath.string());
		}
		if (!std::filesystem::is_regular_file(scene.sourcePath))
		{
			continue;
		}
		if (description.sky && !description.sky->image.texturePath.empty())
		{
			plan.skySources.try_emplace(description.sky->image.texturePath, path.parent_path() / "Assets");
		}
		plan.scenes.push_back(std::move(scene));
	}
	return plan;
}
