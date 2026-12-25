// Builds Ozz animations from the imported animation clips of one scene.

#pragma once

#include "SceneCooker/Public/CookedSceneBuild.h"
#include "SourceImporters/Public/Types/ImportedScene.h"

#include <string_view>

void BuildCookedAnimations(const ImportedScene& importedScene, std::string_view sceneAssetId, CookedSceneBuild& outBuild);
