#pragma once

#include "Assets/Public/Cooked/DefaultTexture.h"

#include <filesystem>

namespace DefaultTextures
{
	const DefaultTextureDesc& GetDesc(DefaultTexture type);
	const char* GetName(DefaultTexture type);
	std::filesystem::path GetPath(DefaultTexture type);
}
