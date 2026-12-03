#include "PCH.h"
#include "Level/Parsing/LevelDocumentFormat.h"
#include "Level/LevelDocumentReader.h"

#include "Level/Parsing/CameraSectionParser.h"
#include "Level/Parsing/LevelParserCommon.h"
#include "Level/Parsing/LevelObjectFields.h"
#include "Level/Parsing/LightingSectionParser.h"
#include "Level/Parsing/SkySectionParser.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <istream>
#include <ostream>
#include <unordered_set>
#include <utility>

static void ParseLevelSectionField(const LevelParsing::ParsedLevelLine& parsedLine, LevelDesc& levelDesc)
{
	if (parsedLine.key == "Name")
	{
		levelDesc.name = Strings::UnquoteCopy(parsedLine.value);
		if (levelDesc.name.empty())
		{
			throw Diagnostics::Error("Level name cannot be empty.");
		}
		return;
	}

	if (parsedLine.key == "SceneAsset")
	{
		std::filesystem::path sceneAsset(Strings::UnquoteCopy(parsedLine.value));
		if (!Paths::IsSceneAssetName(sceneAsset))
		{
			throw Diagnostics::Error("SceneAsset must be a single relative asset name without a file extension.");
		}
		levelDesc.sceneAsset = std::move(sceneAsset);
		return;
	}
	if (parsedLine.key == "ImportSceneLights")
	{
		levelDesc.bImportSceneLights = LevelParsing::ParseBool(parsedLine.value, "ImportSceneLights");
		return;
	}
	if (parsedLine.key == "SceneCamera")
	{
		levelDesc.sceneCamera = parsedLine.value == "Level" ? kUseLevelCamera : LevelParsing::ParseSourceRecord(parsedLine.value);
		return;
	}
	throw Diagnostics::Error("Unsupported level field: " + parsedLine.key);
}

static void ParseField(LevelParsing::LevelFileSection currentSection, const LevelParsing::ParsedLevelLine& parsedLine, LevelDesc& levelDesc)
{
	switch (currentSection)
	{
		case LevelParsing::LevelFileSection::Level:
			ParseLevelSectionField(parsedLine, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Camera:
			LevelParsing::ParseCameraSectionField(parsedLine, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Sky:
			LevelParsing::ParseSkySectionField(parsedLine, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Lighting:
			LevelParsing::ParseLightingSectionField(parsedLine, levelDesc);
			return;

		case LevelParsing::LevelFileSection::Objects:
			if (levelDesc.objects.size() == LevelParsing::MaximumLevelObjects)
			{
				throw Diagnostics::Error("Level exceeds its scene object override count.");
			}
			levelDesc.objects.push_back(LevelParsing::ParseLevelObject(parsedLine.key, parsedLine.value));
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

static void ParseDescriptionLine(std::string line, LevelParsing::LevelFileSection& section, std::uint32_t& sections, std::unordered_set<std::string>& fields, LevelDesc& description)
{
	line = Strings::TrimCopy(line);
	if (line.empty() || line[0] == '#' || line[0] == ';')
	{
		return;
	}
	if (line.front() == '[' && line.back() == ']')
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
	const auto field = LevelParsing::ParseField(line);
	if (section != LevelParsing::LevelFileSection::Objects && !fields.insert(field.key).second)
	{
		throw Diagnostics::Error("Duplicate level field: " + field.key);
	}
	ParseField(section, field, description);
}

static LevelDesc ReadDescription(std::istream& input, const std::filesystem::path& sourcePath)
{
	LevelParsing::LevelFileSection section = LevelParsing::LevelFileSection::None;
	LevelDesc description;
	std::uint32_t sections = 0;
	std::unordered_set<std::string> fields;
	std::size_t documentBytes = 0;
	std::size_t lineNumber = 0;
	for (std::string line; std::getline(input, line);)
	{
		++lineNumber;
		if (line.size() > 64u * 1024u || line.size() + 1 > LevelParsing::MaximumLevelBytes - documentBytes)
		{
			throw Diagnostics::Error("Level document exceeds its text limit.");
		}
		documentBytes += line.size() + 1;
		try
		{
			ParseDescriptionLine(std::move(line), section, sections, fields, description);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("{} ({}:{})", error.what(), sourcePath.string(), lineNumber));
		}
	}
	if (input.bad())
	{
		throw Diagnostics::Error(std::format("Failed while reading level file '{}'.", sourcePath.string()));
	}
	return description;
}

LevelDesc LevelParsing::ReadLevelDescription(std::istream& input, const std::filesystem::path& sourcePath)
{
	LevelDesc description = ReadDescription(input, sourcePath);
	if (description.name.empty())
	{
		throw Diagnostics::Error(std::format("Level file '{}' has no level name.", sourcePath.string()));
	}
	ValidateCameraSection(description);
	ValidateLightingSection(description);
	ValidateLevelObjects(description);
	return description;
}

void LevelParsing::WriteLevelDescription(std::ostream& output, const LevelDesc& description)
{
	WriteLevelSection(output, description);
	WriteCameraSection(output, description);
	WriteSkySection(output, description);
	WriteLightingSection(output, description);
	WriteLevelObjects(output, description);
}
