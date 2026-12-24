#pragma once

#include "Assets/Public/Cooked/CookedTextureReference.h"

#include "Assets/Public/Scene/Materials/MaterialProperties.h"

#include <vector>

struct MaterialDesc
{
	Assets::MaterialProperties properties;
	std::vector<Assets::CookedTextureReference> textureReferences;
};
