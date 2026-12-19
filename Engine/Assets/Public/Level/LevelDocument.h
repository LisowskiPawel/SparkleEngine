#pragma once

#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Level/LevelDesc.h"

#include <filesystem>
#include <iosfwd>
#include <string_view>

namespace LevelParsing
{
	SPARKLE_ASSETS_API LevelDesc ReadLevelDescription(const std::filesystem::path& sourcePath);
	SPARKLE_ASSETS_API LevelDesc ReadLevelDescription(std::string_view text, const std::filesystem::path& sourcePath);
	SPARKLE_ASSETS_API void WriteLevelDescription(std::ostream& output, const LevelDesc& description);

	SPARKLE_ASSETS_API bool CanUseSkyTexture(std::string_view texture);
	SPARKLE_ASSETS_API void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky);
}
