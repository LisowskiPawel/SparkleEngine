#pragma once

#include "GameFramework/Public/Level/LevelDesc.h"
#include "Level/Parsing/LevelParserCommon.h"

#include <iosfwd>

namespace LevelParsing
{
	void ValidateLightingSection(const LevelDesc& levelDesc);
	void WriteLightingSection(std::ostream& output, const LevelDesc& levelDesc);
}
