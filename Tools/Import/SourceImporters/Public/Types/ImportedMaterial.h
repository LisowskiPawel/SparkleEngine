#pragma once

#include "SourceImporters/Public/Types/ImportedTextureSource.h"
#include "Assets/Public/Scene/Materials/MaterialProperties.h"

#include <vector>

struct ImportedMaterial
{
	Assets::MaterialProperties properties;
	std::vector<ImportedTextureSource> textureSources;
};
