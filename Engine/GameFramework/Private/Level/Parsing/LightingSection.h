#pragma once

#include "GameFramework/Public/Level/LevelDesc.h"

#include <iosfwd>
#include <string_view>

namespace LevelParsing
{
	void ParseLightField(std::string_view key, std::string_view value, std::vector<SceneLightDesc>& lights);
	void ValidateLightingSection(const LevelDesc& levelDesc);
	void WriteLightingSection(std::ostream& output, const LevelDesc& levelDesc);
}
