#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedMaterialAsset.h"
#include "GameFramework/Public/Assets/Cooked/CookedTextureReference.h"

#include <vector>

struct CookedMaterialAssetBuild
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	Assets::CookedMaterialAssetHeader header;
	std::vector<Assets::CookedTextureReference> textureReferences;
};
