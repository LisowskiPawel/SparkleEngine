#pragma once

#include "CookedSceneBuild.h"
#include "Types/ImportedScene.h"

#include <string_view>

namespace CookedSceneSkeletonBuilder
{
	void BuildSkeletons(const ImportedScene& importedScene, std::string_view sceneAssetId, CookedSceneBuild& outBuild);
}
