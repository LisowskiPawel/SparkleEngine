#pragma once

#include "Level/LevelDesc.h"

#include <filesystem>

namespace LevelParsing
{
	SPARKLE_ENGINE_API LevelDesc ReadLevelDescription(const std::filesystem::path& sourcePath);
}
