#pragma once

#include "Assets/Public/Level/LevelDesc.h"

namespace LevelParsing
{
	class LevelArchive;

	void SerializeLights(LevelArchive& archive, LevelDesc& level);
	void ValidateLights(const LevelDesc& level);

	void SerializeObjects(LevelArchive& archive, LevelDesc& level);
	void ValidateObjects(LevelDesc& level);
}
