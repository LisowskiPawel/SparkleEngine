#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <iosfwd>
#include <string_view>

namespace LevelParsing
{
	void ParseCameraSectionField(std::string_view key, std::string_view value, LevelDesc& description);
	void ValidateCameraSection(const LevelDesc& description);
	void WriteCameraSection(std::ostream& output, const LevelDesc& description);

	void ParseSkySectionField(std::string_view key, std::string_view value, LevelDesc& description);
	void WriteSkySection(std::ostream& output, const LevelDesc& description);

	void ParseLightField(std::string_view key, std::string_view value, LevelDesc& description);
	void ValidateLightingSection(const LevelDesc& description);
	void WriteLightingSection(std::ostream& output, const LevelDesc& description);

	std::uint32_t ParseSourceRecord(std::string_view text);
	void ParseObjectField(std::string_view key, std::string_view value, LevelDesc& description);
	void ValidateLevelObjects(LevelDesc& description);
	void WriteLevelObjects(std::ostream& output, const LevelDesc& description);
}
