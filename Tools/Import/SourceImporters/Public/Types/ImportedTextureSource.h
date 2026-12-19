#pragma once

#include "Assets/Public/Cooked/TextureGroup.h"
#include "Assets/Public/Cooked/TextureProperties.h"

#include <filesystem>

struct ImportedTextureSource
{
	TextureGroup textureGroup = TextureGroup::Default;
	std::filesystem::path sourcePath;
	TextureChannelMask channelMask = TextureChannelMask::Rgba;
	TextureCoordinateMapping mapping;
};
