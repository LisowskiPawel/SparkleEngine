#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <filesystem>

struct LevelAsset final
{
	LevelDesc Description;
	std::filesystem::path SourcePath;
};
