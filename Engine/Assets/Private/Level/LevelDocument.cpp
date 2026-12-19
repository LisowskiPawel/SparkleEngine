#include "Assets/Public/Level/LevelDocument.h"

#include "Level/CameraSectionParser.h"
#include "Level/LevelParserCommon.h"
#include "Level/LevelObjectFields.h"
#include "Level/LightingSection.h"
#include "Level/SkySectionParser.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <iomanip>
#include <ostream>
#include <unordered_set>
#include <utility>

static void ParseLevelSectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc)
{
	if (key == "Name")
	{
		levelDesc.name = Strings::UnquoteCopy(value);
		if (levelDesc.name.empty())
		{
			throw Diagnostics::Error("Level name cannot be empty.");
		}
		return;
	}

	if (key == "SceneAsset")
	{
		std::filesystem::path sceneAsset(Strings::UnquoteCopy(value));
		if (!Paths::IsSceneAssetName(sceneAsset))
		{
			throw Diagnostics::Error("SceneAsset must be a single relative asset name without a file extension.");
		}
		levelDesc.sceneAsset = std::move(sceneAsset);
		return;
	}
	if (key == "ImportSceneLights")
	{
		levelDesc.bImportSceneLights = LevelParsing::ParseBool(value, "ImportSceneLights");
		return;
	}
	if (key == "SceneCamera")
	{
		levelDesc.sceneCamera = value == "Level" ? kUseLevelCamera : LevelParsing::ParseSourceRecord(value);
		return;
	}
	throw Diagnostics::Error("Unsupported level field: " + std::string(key));
}

static void ParseField(LevelParsing::LevelFileSection currentSection, std::string_view key, std::string_view value, LevelDesc& levelDesc)
{
	switch (currentSection)
	{
		case LevelParsing::LevelFileSection::Level:
			ParseLevelSectionField(key, value, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Camera:
			LevelParsing::ParseCameraSectionField(key, value, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Sky:
			LevelParsing::ParseSkySectionField(key, value, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Lighting:
			LevelParsing::ParseLightField(key, value, levelDesc.lights);
			return;

		case LevelParsing::LevelFileSection::Objects:
			if (levelDesc.objects.size() == LevelParsing::MaximumLevelObjects)
			{
				throw Diagnostics::Error("Level exceeds its scene object override count.");
			}
			levelDesc.objects.push_back(LevelParsing::ParseLevelObject(key, value));
			return;

		case LevelParsing::LevelFileSection::None:
		default:
			throw Diagnostics::Error("Level field appears outside a supported section.");
	}
}

static void WriteLevelSection(std::ostream& output, const LevelDesc& levelDesc)
{
	output << "[Level]\n";
	output << "Name = " << levelDesc.name << '\n';
	if (!levelDesc.sceneAsset.empty())
	{
		output << "SceneAsset = " << levelDesc.sceneAsset.generic_string() << '\n';
	}
	if (!levelDesc.bImportSceneLights)
	{
		output << "ImportSceneLights = false\n";
	}
	if (levelDesc.sceneCamera)
	{
		output << "SceneCamera = " << (*levelDesc.sceneCamera == kUseLevelCamera ? "Level" : std::to_string(*levelDesc.sceneCamera)) << '\n';
	}
	output << '\n';
}

static void ParseDescriptionLine(std::string_view line, LevelParsing::LevelFileSection& section, std::uint32_t& sections, std::unordered_set<std::string_view>& fields, LevelDesc& description)
{
	line = Strings::TrimAsciiWhitespace(line);
	if (line.empty())
	{
		return;
	}
	const bool bComment = line.front() == '#' || line.front() == ';';
	if (bComment)
	{
		return;
	}
	const bool bSection = line.front() == '[' && line.back() == ']';
	if (bSection)
	{
		section = LevelParsing::ParseSection(line);
		const auto sectionBit = 1u << static_cast<unsigned>(section);
		if ((sections & sectionBit) != 0)
		{
			throw Diagnostics::Error("Duplicate level section.");
		}
		sections |= sectionBit;
		fields.clear();
		return;
	}
	std::string_view key;
	std::string_view value;
	if (!Strings::TrySplitKeyValue(line, '=', key, value))
	{
		throw Diagnostics::Error("Malformed level field.");
	}
	const bool bUniqueFieldRequired = section != LevelParsing::LevelFileSection::Objects;
	const bool bDuplicateField = bUniqueFieldRequired && !fields.emplace(key).second;
	if (bDuplicateField)
	{
		throw Diagnostics::Error("Duplicate level field: " + std::string(key));
	}
	ParseField(section, key, value, description);
}

LevelDesc LevelParsing::ReadLevelDescription(std::string_view text, const std::filesystem::path& sourcePath)
{
	if (text.size() > MaximumLevelBytes)
	{
		throw Diagnostics::Error(std::format("Level document exceeds its text limit ({}).", sourcePath.string()));
	}
	LevelFileSection section = LevelFileSection::None;
	LevelDesc description;
	std::uint32_t sections = 0;
	std::unordered_set<std::string_view> fields;
	constexpr std::size_t MaximumLineBytes = 64u * 1024u;

	for (std::size_t lineNumber = 1; !text.empty(); ++lineNumber)
	{
		const auto end = text.find('\n');
		const auto line = text.substr(0, end);
		try
		{
			if (line.size() > MaximumLineBytes || line.find('\0') != std::string_view::npos)
			{
				throw Diagnostics::Error("Level line exceeds its text limit or contains a NUL byte.");
			}
			ParseDescriptionLine(line, section, sections, fields, description);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("{} ({}:{})", error.what(), sourcePath.string(), lineNumber));
		}
		text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
	}

	if (description.name.empty())
	{
		throw Diagnostics::Error(std::format("Level file '{}' has no level name.", sourcePath.string()));
	}
	ValidateCameraSection(description);
	ValidateLightingSection(description);
	ValidateLevelObjects(description);
	return description;
}

LevelDesc LevelParsing::ReadLevelDescription(const std::filesystem::path& sourcePath)
{
	std::string text;
	std::string error;
	if (!Files::TryReadAllText(sourcePath, text, error, MaximumLevelBytes))
	{
		throw Diagnostics::Error(error);
	}
	return ReadLevelDescription(text, sourcePath);
}

void LevelParsing::WriteLevelDescription(std::ostream& output, const LevelDesc& description)
{
	output << std::setprecision(9);
	WriteLevelSection(output, description);
	WriteCameraSection(output, description);
	WriteSkySection(output, description);
	WriteLightingSection(output, description);
	WriteLevelObjects(output, description);
}
