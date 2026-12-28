// Authored inputs shared by source discovery and cooking. A level can have no imported scene.

#pragma once

#include "SceneRecipe/Public/SceneImportSettings.h"

#include <filesystem>
#include <string>

struct ProjectScene final
{
	std::string LevelId;
	std::filesystem::path SourcePath;
	std::filesystem::path LevelPath;
	std::filesystem::path RecipePath;
	SceneImportSettings ImportSettings;
};

ProjectScene ReadProjectScene(const std::filesystem::path& levelPath);
