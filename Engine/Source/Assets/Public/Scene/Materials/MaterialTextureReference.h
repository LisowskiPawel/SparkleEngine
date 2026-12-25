// Describes one texture a material samples and how it maps onto the surface.

#pragma once

#include "Assets/Public/Scene/Textures/TextureGroup.h"
#include "Assets/Public/Scene/Textures/TextureProperties.h"

#include <string>

namespace Assets
{
	struct MaterialTextureReference
	{
		std::string texturePath;
		TextureGroup textureGroup = TextureGroup::Diffuse;
		TextureCoordinateMapping mapping;
	};
}
