#pragma once

#include "GameFramework/Public/Level/LevelDesc.h"
#include "Level/Parsing/LevelParserCommon.h"

#include <iosfwd>

namespace LevelParsing
{
	void ParseSkySectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc);
	bool CanUseSkyTexture(std::string_view texture);
	void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky);
	void WriteSkySection(std::ostream& output, const LevelDesc& levelDesc);
}
