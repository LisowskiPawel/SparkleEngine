#pragma once

#include "CookedSceneBuild.h"
#include "Types/ImportedScene.h"

namespace CookedSceneMaterialVariantBuilder
{
	void BuildMaterialVariants(const ImportedScene& importedScene, CookedSceneBuild& outBuild);
}
