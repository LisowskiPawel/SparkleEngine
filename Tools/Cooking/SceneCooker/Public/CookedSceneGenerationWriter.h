#pragma once

#include "Assets/Public/Publication/FileSetPublication.h"

#include <filesystem>
#include <vector>

struct CookedSceneBuild;

class CookedSceneGenerationWriter final
{
public:
	static void Stage(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, std::vector<Files::FilePublication>& publication);
};
