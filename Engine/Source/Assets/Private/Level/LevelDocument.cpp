#include "Assets/Public/Level/LevelDocument.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Level/LevelArchive.h"
#include "Level/LevelSections.h"

#include <algorithm>
#include <array>
#include <format>
#include <ranges>
#include <unordered_set>
#include <utility>

namespace LevelParsing
{
	static constexpr std::size_t MaximumLevelBytes = 256u * 1024u * 1024u;

	static void SerializeSceneAsset(LevelArchive& archive, std::filesystem::path& sceneAsset)
	{
		std::string name = sceneAsset.generic_string();
		archive.Serialize("SceneAsset", name);
		if (!name.empty() && !Paths::IsSceneAssetName(name))
		{
			throw Diagnostics::Error("SceneAsset must be a single relative asset name without a file extension.");
		}
		sceneAsset = std::move(name);
	}

	static void SerializeSceneCamera(LevelArchive& archive, std::optional<std::uint32_t>& sceneCamera)
	{
		std::string camera;
		if (sceneCamera)
		{
			camera = *sceneCamera == kUseLevelCamera ? "Level" : std::to_string(*sceneCamera);
		}
		archive.Serialize("SceneCamera", camera);
		if (!camera.empty())
		{
			sceneCamera = camera == "Level" ? kUseLevelCamera : ParseIndex(camera, "scene camera record");
		}
	}

	static void SerializeLevel(LevelArchive& archive, LevelDesc& level)
	{
		archive.Serialize("Name", level.name);
		SerializeSceneAsset(archive, level.sceneAsset);
		SerializeSceneCamera(archive, level.sceneCamera);
		if (archive.IsLoading() || !level.bImportSceneLights)
		{
			archive.Serialize("ImportSceneLights", level.bImportSceneLights);
		}
	}

	static void SerializeCamera(LevelArchive& archive, LevelDesc& level)
	{
		auto& camera = level.cameraDesc;
		archive.Serialize("Position", camera.position);
		archive.Serialize("YawRadians", camera.yawRadians);
		archive.Serialize("PitchRadians", camera.pitchRadians);
		archive.Serialize("FovYDegrees", camera.fovYDegrees);
		archive.Serialize("NearZ", camera.nearZ);
		archive.Serialize("FarZ", camera.farZ);
	}

	static void SerializeSky(LevelArchive& archive, LevelDesc& level)
	{
		if (!archive.IsLoading() && !level.sky)
		{
			return;
		}

		auto& sky = level.sky ? *level.sky : level.sky.emplace();
		archive.Serialize("Enabled", sky.bEnabled);
		archive.Serialize("Color", sky.color);
		archive.Serialize("Brightness", sky.brightness);
		archive.Serialize("Texture", sky.texturePath);
		if (!sky.texturePath.empty() && !Filesystem::IsCookedTextureReference(sky.texturePath))
		{
			throw Diagnostics::Error("Sky texture must be a relative cooked texture reference.");
		}
	}

	struct LevelSection final
	{
		std::string_view Name;
		void (*Serialize)(LevelArchive& archive, LevelDesc& level);
	};

	static constexpr std::array kSections{
		LevelSection{"Level", SerializeLevel},
		LevelSection{"Camera", SerializeCamera},
		LevelSection{"Sky", SerializeSky},
		LevelSection{"Lighting", SerializeLights},
		LevelSection{"Objects", SerializeObjects},
	};

	class LevelReader final
	{
	public:
		void ReadLine(std::string_view line);

		LevelDesc Level;

	private:
		void StartSection(std::string_view header);
		void ReadField(std::string_view key, std::string_view value);

		const LevelSection* m_section = nullptr;
		std::unordered_set<std::string_view> m_seenSections;
		std::unordered_set<std::string_view> m_seenFields;
	};

	void LevelReader::StartSection(std::string_view header)
	{
		const auto name = Strings::TrimAsciiWhitespace(header.substr(1, header.size() - 2));
		const auto section = std::ranges::find(kSections, name, &LevelSection::Name);
		if (section == kSections.end() || !m_seenSections.emplace(name).second)
		{
			throw Diagnostics::Error(std::format("Unsupported or duplicate level section '{}'.", name));
		}
		m_section = &*section;
		m_seenFields.clear();
	}

	void LevelReader::ReadField(std::string_view key, std::string_view value)
	{
		if (!m_section)
		{
			throw Diagnostics::Error("Level field appears outside a supported section.");
		}
		if (!m_seenFields.emplace(key).second)
		{
			throw Diagnostics::Error(std::format("Duplicate level field '{}'.", key));
		}

		LevelArchive archive(key, value);
		m_section->Serialize(archive, Level);
		if (!archive.IsFieldRecognized())
		{
			throw Diagnostics::Error(std::format("Unsupported field '{}' in level section '{}'.", key, m_section->Name));
		}
	}

	void LevelReader::ReadLine(std::string_view line)
	{
		constexpr std::size_t MaximumLineBytes = 64u * 1024u;
		if (line.size() > MaximumLineBytes || line.find('\0') != std::string_view::npos)
		{
			throw Diagnostics::Error("Level line exceeds its text limit or contains a NUL byte.");
		}

		const auto token = Strings::ReadSectionedTextLine(line);
		using enum Strings::SectionedTextLineKind;
		switch (token.Kind)
		{
			case Ignored:
				break;
			case Section:
				StartSection(token.Key);
				break;
			case Field:
				ReadField(token.Key, token.Value);
				break;
			case Malformed:
				throw Diagnostics::Error("Malformed level field.");
		}
	}

	static void ValidateLevel(LevelDesc& level)
	{
		const auto& camera = level.cameraDesc;
		if (level.name.empty())
		{
			throw Diagnostics::Error("Level has no name.");
		}
		if (camera.fovYDegrees <= 0.0f || camera.fovYDegrees >= 180.0f)
		{
			throw Diagnostics::Error("Camera FOV must be between 0 and 180 degrees.");
		}
		if (camera.nearZ <= 0.0f || camera.farZ <= camera.nearZ)
		{
			throw Diagnostics::Error("Camera clip planes must be positive and ordered.");
		}
		ValidateLights(level);
		ValidateObjects(level);
	}

	LevelDesc ReadLevelDescription(std::string_view text, const std::filesystem::path& sourcePath)
	{
		LevelReader reader;
		std::size_t lineNumber = 0;
		try
		{
			if (text.size() > MaximumLevelBytes)
			{
				throw Diagnostics::Error("Level document exceeds its text limit.");
			}
			for (const auto line : text | std::views::split('\n'))
			{
				++lineNumber;
				reader.ReadLine(std::string_view(line.begin(), line.end()));
			}
			ValidateLevel(reader.Level);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("{} ({}:{})", error.what(), Strings::ToNarrow(sourcePath.native()), lineNumber));
		}
		return std::move(reader.Level);
	}

	LevelDesc ReadLevelDescription(const std::filesystem::path& sourcePath)
	{
		const std::string text = Files::ReadFileText(sourcePath, MaximumLevelBytes);
		return ReadLevelDescription(text, sourcePath);
	}

	std::string WriteLevelDescription(LevelDesc level)
	{
		std::string output;
		for (const auto& section : kSections)
		{
			std::string fields;
			LevelArchive archive(fields);
			section.Serialize(archive, level);
			if (!fields.empty())
			{
				output += std::format("[{}]\n{}\n", section.Name, fields);
			}
		}
		return output;
	}

	void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky)
	{
		const bool bHasReference = sky && !sky->texturePath.empty();
		if (bHasReference && !Filesystem::ResolveCookedTexturePath(sky->texturePath))
		{
			throw Diagnostics::Error("Cooked level sky texture is unavailable: " + sky->texturePath);
		}
	}
}
