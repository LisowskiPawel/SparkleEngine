// Resolves imported scene paths relative to their owning level.

#include "SceneRecipe/Public/ProjectScene.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <nlohmann/json.hpp>

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RequiredSourceAnimation, sourceIndex, name, channelCount)

ProjectScene ReadProjectScene(const std::filesystem::path& levelPath)
{
	ProjectScene scene;
	scene.LevelId = levelPath.stem().string();
	scene.LevelPath = levelPath;
	scene.RecipePath = levelPath.parent_path() / "Scene.json";
	const bool bIsRegularFile = std::filesystem::is_regular_file(scene.RecipePath);
	if (!bIsRegularFile)
	{
		return scene;
	}

	const std::string recipePathText = Files::ReadFileText(scene.RecipePath);
	const auto recipe = nlohmann::json::parse(recipePathText);

	const auto assets = levelPath.parent_path() / "Assets";
	scene.SourcePath = (assets / recipe.at("sourcePath").get<std::filesystem::path>()).lexically_normal();
	const bool bIsUnderRoot = Paths::IsUnderRoot(scene.SourcePath, assets);
	if (!bIsUnderRoot)
	{
		throw Diagnostics::Error("Scene source must stay inside the level assets: " + scene.LevelId);
	}

	const bool bHasRequiredAnimation = recipe.contains("requiredAnimation");
	if (bHasRequiredAnimation)
	{
		scene.ImportSettings.RequiredAnimation = recipe.at("requiredAnimation").get<RequiredSourceAnimation>();
	}

	scene.ImportSettings.bSpecularTextureIsOrm = recipe.value("specularTextureIsOrm", false);
	scene.ImportSettings.bNormalMapYDown = recipe.value("normalMapYDown", false);

	return scene;
}
