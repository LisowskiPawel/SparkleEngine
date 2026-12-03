#include "PCH.h"
#include "Level/Parsing/LevelDocumentFormat.h"
#include "Level/LevelDocumentReader.h"

#include "Level/Parsing/CameraSectionParser.h"
#include "Level/Parsing/LevelParserCommon.h"
#include "Level/Parsing/LevelObjectFields.h"
#include "Level/Parsing/LightingSectionParser.h"
#include "Level/Parsing/Lighting/LightFieldParser.h"
#include "Level/Parsing/SkySectionParser.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <fstream>
#include <istream>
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

static void ParseDescriptionLine(std::string_view line, LevelParsing::LevelFileSection& section, std::uint32_t& sections, std::unordered_set<std::string>& fields, LevelDesc& description)
{
	line = Strings::TrimAsciiWhitespace(line);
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
	std::string_view key;
	std::string_view value;
	if (!Strings::TrySplitKeyValue(line, '=', key, value))
	{
		throw Diagnostics::Error("Malformed level field.");
	}
	if (section != LevelParsing::LevelFileSection::Objects && !fields.emplace(key).second)
	{
		throw Diagnostics::Error("Duplicate level field: " + std::string(key));
	}
	ParseField(section, key, value, description);
}

static LevelDesc ReadDescription(std::istream& input, const std::filesystem::path& sourcePath)
{
	LevelParsing::LevelFileSection section = LevelParsing::LevelFileSection::None;
	LevelDesc description;
	std::uint32_t sections = 0;
	std::unordered_set<std::string> fields;
	std::size_t documentBytes = 0;
	std::size_t lineNumber = 0;
	constexpr std::size_t MaximumLineBytes = 64u * 1024u;
	std::string buffer(MaximumLineBytes + 2, '\0');
	for (;;)
	{
		input.getline(buffer.data(), static_cast<std::streamsize>(buffer.size()));
		if (input.bad())
		{
			throw Diagnostics::Error(std::format("Failed while reading level file '{}'.", sourcePath.string()));
		}

		const auto readBytes = static_cast<std::size_t>(input.gcount());
		const bool bAtEnd = input.eof();
		if (readBytes == 0 && bAtEnd)
		{
			break;
		}
		++lineNumber;
		const std::size_t delimiterBytes = !bAtEnd && readBytes != 0;
		const std::size_t lineBytes = readBytes - delimiterBytes;
		const bool bLineTooLong = lineBytes > MaximumLineBytes || input.fail();
		if (bLineTooLong || readBytes > LevelParsing::MaximumLevelBytes - documentBytes)
		{
			throw Diagnostics::Error(std::format("Level document exceeds its text limit ({}:{}).", sourcePath.string(), lineNumber));
		}
		documentBytes += readBytes;
		try
		{
			const std::string_view line(buffer.data(), lineBytes);
			if (line.find('\0') != std::string_view::npos)
			{
				throw Diagnostics::Error("Level document contains a NUL byte.");
			}
			ParseDescriptionLine(line, section, sections, fields, description);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("{} ({}:{})", error.what(), sourcePath.string(), lineNumber));
		}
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

LevelDesc LevelParsing::ReadLevelDescription(const std::filesystem::path& sourcePath)
{
	std::ifstream input(sourcePath, std::ios::binary);
	if (!input)
	{
		throw Diagnostics::Error(std::format("Failed to open level file '{}'.", sourcePath.string()));
	}
	return ReadLevelDescription(input, sourcePath);
}

void LevelParsing::WriteLevelDescription(std::ostream& output, const LevelDesc& description)
{
	WriteLevelSection(output, description);
	WriteCameraSection(output, description);
	WriteSkySection(output, description);
	WriteLightingSection(output, description);
	WriteLevelObjects(output, description);
}
