#pragma once

#include "Assets/Public/Publication/FileSetPublication.h"

#include <filesystem>
#include <vector>

struct CookedSceneBuild;

class CookedSceneGenerationWriter final
{
public:
	static std::vector<Files::FilePublication> Stage(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::FileSetPublisher& publisher);
};
