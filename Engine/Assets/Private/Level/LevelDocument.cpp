#include "Assets/Public/Level/LevelDocument.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Level/LevelSections.h"
#include "Level/LevelTextFields.h"

#include <algorithm>
#include <array>
#include <format>
#include <iomanip>
#include <ostream>
#include <ranges>
#include <unordered_set>
#include <utility>

namespace LevelParsing
{
	static constexpr std::size_t MaximumLevelBytes = 256u * 1024u * 1024u;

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
			levelDesc.bImportSceneLights = ParseBool(value, key);
			return;
		}
		if (key == "SceneCamera")
		{
			levelDesc.sceneCamera = value == "Level" ? kUseLevelCamera : ParseSourceRecord(value);
			return;
		}
		throw Diagnostics::Error("Unsupported level field: " + std::string(key));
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

	struct LevelSection final
	{
		std::string_view Name;
		void (*Read)(std::string_view key, std::string_view value, LevelDesc& description);
		void (*Write)(std::ostream& output, const LevelDesc& description);
		bool bUniqueFields = true;
	};

	static constexpr std::array kSections{
		LevelSection{"Level", ParseLevelSectionField, WriteLevelSection},
		LevelSection{"Camera", ParseCameraSectionField, WriteCameraSection},
		LevelSection{"Sky", ParseSkySectionField, WriteSkySection},
		LevelSection{"Lighting", ParseLightField, WriteLightingSection},
		LevelSection{"Objects", ParseObjectField, WriteLevelObjects, false},
	};

	static const LevelSection& StartSection(std::string_view header, std::array<bool, kSections.size()>& seen)
	{
		const auto name = Strings::TrimAsciiWhitespace(header.substr(1, header.size() - 2));
		const auto section = std::ranges::find(kSections, name, &LevelSection::Name);
		if (section == kSections.end())
		{
			throw Diagnostics::Error(std::format("Unsupported level section '{}'.", name));
		}
		if (std::exchange(seen[section - kSections.begin()], true))
		{
			throw Diagnostics::Error("Duplicate level section.");
		}
		return *section;
	}

	LevelDesc ReadLevelDescription(std::string_view text, const std::filesystem::path& sourcePath)
	{
		if (text.size() > MaximumLevelBytes)
		{
			throw Diagnostics::Error(std::format("Level document exceeds its text limit ({}).", sourcePath.string()));
		}

		LevelDesc description;
		const LevelSection* section = nullptr;
		std::array<bool, kSections.size()> seen{};
		std::unordered_set<std::string_view> fields;
		std::size_t lineNumber = 0;
		try
		{
			for (const auto raw : text | std::views::split('\n'))
			{
				++lineNumber;
				constexpr std::size_t MaximumLineBytes = 64u * 1024u;
				const std::string_view line(raw.begin(), raw.end());
				if (line.size() > MaximumLineBytes || line.find('\0') != std::string_view::npos)
				{
					throw Diagnostics::Error("Level line exceeds its text limit or contains a NUL byte.");
				}

				const auto token = Strings::ReadSectionedTextLine(line);
				using enum Strings::SectionedTextLineKind;
				switch (token.Kind)
				{
					case Ignored:
						continue;
					case Section:
						section = &StartSection(token.Key, seen);
						fields.clear();
						break;
					case Malformed:
						throw Diagnostics::Error("Malformed level field.");
					case Field:
						if (!section)
						{
							throw Diagnostics::Error("Level field appears outside a supported section.");
						}
						if (section->bUniqueFields && !fields.emplace(token.Key).second)
						{
							throw Diagnostics::Error("Duplicate level field: " + std::string(token.Key));
						}
						section->Read(token.Key, token.Value, description);
						break;
				}
			}
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("{} ({}:{})", error.what(), sourcePath.string(), lineNumber));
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

	LevelDesc ReadLevelDescription(const std::filesystem::path& sourcePath)
	{
		std::string text;
		std::string error;
		if (!Files::TryReadAllText(sourcePath, text, error, MaximumLevelBytes))
		{
			throw Diagnostics::Error(error);
		}
		return ReadLevelDescription(text, sourcePath);
	}

	void WriteLevelDescription(std::ostream& output, const LevelDesc& description)
	{
		output << std::setprecision(9);
		for (const auto& section : kSections)
		{
			section.Write(output, description);
		}
	}
}
