// Loads and saves an authored level description.

#pragma once

#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Level/LevelDesc.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace LevelParsing
{
	SPARKLE_ASSETS_API std::vector<std::filesystem::path> ListLevelDocuments(const std::filesystem::path& projectRoot);
	SPARKLE_ASSETS_API LevelDesc ReadLevelDescription(const std::filesystem::path& sourcePath);
	SPARKLE_ASSETS_API LevelDesc ReadLevelDescription(std::string_view text, const std::filesystem::path& sourcePath);
	SPARKLE_ASSETS_API std::string WriteLevelDescription(LevelDesc level);

	SPARKLE_ASSETS_API void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky);
}
