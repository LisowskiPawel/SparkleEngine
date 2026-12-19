#pragma once

#include "Assets/Public/Level/LevelDesc.h"
#include "Level/LevelParserCommon.h"

#include <iosfwd>

namespace LevelParsing
{
	void ParseCameraSectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc);
	void ValidateCameraSection(const LevelDesc& levelDesc);
	void WriteCameraSection(std::ostream& output, const LevelDesc& levelDesc);
}
