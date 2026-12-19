#pragma once

#include "Assets/Public/Cooked/CookedMaterialAsset.h"
#include "Assets/Public/Cooked/CookedTextureReference.h"

#include <vector>

struct CookedMaterialAssetBuild
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	Assets::CookedMaterialAssetHeader header;
	std::vector<Assets::CookedTextureReference> textureReferences;
};
