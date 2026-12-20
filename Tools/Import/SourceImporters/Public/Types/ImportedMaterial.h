#pragma once

#include "ImportedTextureSource.h"
#include "Assets/Public/Cooked/CookedMaterialAsset.h"

#include <vector>

struct ImportedMaterial
{
	Assets::CookedMaterialAssetHeader header;
	std::vector<ImportedTextureSource> textureSources;
};
