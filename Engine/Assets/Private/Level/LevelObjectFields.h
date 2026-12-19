#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <iosfwd>
#include <string_view>

namespace LevelParsing
{
	inline constexpr std::size_t MaximumLevelBytes = 256u * 1024u * 1024u;
	inline constexpr std::size_t MaximumLevelObjects = 1u << 20u;

	std::uint32_t ParseSourceRecord(std::string_view text);
	LevelObjectOverride ParseLevelObject(std::string_view identity, std::string_view fields);
	void ValidateLevelObjects(LevelDesc& description);
	void WriteLevelObjects(std::ostream& output, const LevelDesc& description);
}
