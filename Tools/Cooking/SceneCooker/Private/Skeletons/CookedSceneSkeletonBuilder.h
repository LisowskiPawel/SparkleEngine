// Builds Ozz skeletons and joint tables from the imported skeletons of one scene.

#pragma once

#include "SceneCooker/Public/CookedSceneBuild.h"
#include "SourceImporters/Public/Types/ImportedScene.h"

#include <string_view>

void BuildCookedSkeletons(const ImportedScene& importedScene, std::string_view sceneAssetId, CookedSceneBuild& outBuild);
