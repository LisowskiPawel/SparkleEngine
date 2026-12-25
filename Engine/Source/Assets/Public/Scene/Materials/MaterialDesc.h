// Describes the surface appearance of one material.

#pragma once

#include "Assets/Public/Scene/Materials/MaterialProperties.h"
#include "Assets/Public/Scene/Materials/MaterialTextureReference.h"

#include <vector>

struct MaterialDesc
{
	Assets::MaterialProperties properties;
	std::vector<Assets::MaterialTextureReference> textureReferences;
};
