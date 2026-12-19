#pragma once

#include "Assets/Public/Level/LevelDesc.h"
#include "Level/LevelParserCommon.h"

#include <iosfwd>

namespace LevelParsing
{
	void ParseSkySectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc);
	void WriteSkySection(std::ostream& output, const LevelDesc& levelDesc);
}
