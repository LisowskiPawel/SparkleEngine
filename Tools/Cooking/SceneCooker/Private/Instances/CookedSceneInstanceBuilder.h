#pragma once

#include "CookedSceneBuild.h"
#include "Types/ImportedScene.h"

namespace CookedSceneInstanceBuilder
{
	void BuildInstances(const ImportedScene& importedScene, CookedSceneBuild& build);
}
