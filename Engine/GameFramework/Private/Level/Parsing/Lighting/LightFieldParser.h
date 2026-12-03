#pragma once

#include "GameFramework/Public/Scene/Lighting/SceneLightDesc.h"
#include "Level/Parsing/LevelParserCommon.h"

#include <vector>

namespace LevelParsing
{
	void ParseLightField(std::string_view key, std::string_view value, std::vector<SceneLightDesc>& lights);
}
