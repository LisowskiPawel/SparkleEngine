#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"
#include "Assets/Public/Cooked/CookedTextureReference.h"

#include "Assets/Public/Scene/Materials/MaterialProperties.h"

#include <vector>

struct CookedMaterialAssetBuild
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	Assets::MaterialProperties properties;
	std::vector<Assets::CookedTextureReference> textureReferences;
};
