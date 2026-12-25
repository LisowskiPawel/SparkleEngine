// Names one source texture file a material samples and how it is used.

#pragma once

#include "Assets/Public/Scene/Textures/TextureGroup.h"
#include "Assets/Public/Scene/Textures/TextureProperties.h"

#include <filesystem>

struct ImportedTextureSource
{
	TextureGroup textureGroup = TextureGroup::Default;
	std::filesystem::path sourcePath;
	TextureChannelMask channelMask = TextureChannelMask::Rgba;
	TextureCoordinateMapping mapping;
};
