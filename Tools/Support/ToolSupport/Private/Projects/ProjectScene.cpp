// Resolves imported scene paths relative to their owning level.

#include "ToolSupport/Public/ProjectScene.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <nlohmann/json.hpp>

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RequiredSourceAnimation, sourceIndex, name, channelCount)

ProjectScene ReadProjectScene(const std::filesystem::path& levelPath)
{
	ProjectScene scene;
	scene.levelId = levelPath.stem().string();
	scene.levelPath = levelPath;
	scene.recipePath = levelPath.parent_path() / "Scene.json";
	if (!std::filesystem::is_regular_file(scene.recipePath))
	{
		return scene;
	}
	const auto recipe = nlohmann::json::parse(Files::ReadFileText(scene.recipePath));
	const auto assets = levelPath.parent_path() / "Assets";
	scene.sourcePath = (assets / recipe.at("sourcePath").get<std::filesystem::path>()).lexically_normal();
	if (!Paths::IsUnderRoot(scene.sourcePath, assets))
	{
		throw Diagnostics::Error("Scene source must stay inside the level assets: " + scene.levelId);
	}
	if (recipe.contains("requiredAnimation"))
	{
		scene.requiredAnimation = recipe.at("requiredAnimation").get<RequiredSourceAnimation>();
	}
	return scene;
}
