// Loads and saves an authored level description.

#include "Assets/Public/Level/LevelDocument.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Level/LevelArchive.h"

#include <algorithm>
#include <array>
#include <format>
#include <ranges>
#include <unordered_set>
#include <utility>

namespace LevelParsing
{
	static constexpr std::size_t MaximumLevelBytes = 256u * 1024u * 1024u;

	// Discover one authored document per level, without traversing downloaded assets.
	std::vector<std::filesystem::path> ListLevelDocuments(const std::filesystem::path& projectRoot)
	{
		std::vector<std::filesystem::path> documents;
		for (const auto& entry : std::filesystem::directory_iterator(projectRoot / "Levels"))
		{
			const auto path = entry.path() / (entry.path().filename().string() + ".level");
			if (entry.is_directory() && std::filesystem::is_regular_file(path))
			{
				documents.push_back(path);
			}
		}
		std::ranges::sort(documents);
		return documents;
	}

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

	static void SerializeLevel(LevelArchive& archive, LevelDesc& level)
	{
		archive.Serialize("Name", level.name);
		SerializeSceneAsset(archive, level.sceneAsset);
		archive.Serialize("ActiveCamera", level.activeCamera);
		if (archive.IsLoading() || !level.bImportSceneCameras)
		{
			archive.Serialize("ImportSceneCameras", level.bImportSceneCameras);
		}
		if (archive.IsLoading() || !level.bImportSceneLights)
		{
			archive.Serialize("ImportSceneLights", level.bImportSceneLights);
		}
	}

	static void SerializeSky(LevelArchive& archive, LevelDesc& level)
	{
		if (!archive.IsLoading() && !level.sky)
		{
			return;
		}

		SceneSkyDesc& sky = level.sky ? *level.sky : level.sky.emplace();
		archive.Serialize("Enabled", sky.bEnabled);
		archive.Serialize("Color", sky.color);
		archive.Serialize("Luminance", sky.image.luminance);
		archive.Serialize("RotationRadians", sky.rotationRadians);
		archive.Serialize("Texture", sky.image.texturePath);
		if (!sky.image.texturePath.empty() && !Filesystem::IsCookedTextureReference(sky.image.texturePath))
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
		LevelSection{"Cameras", SerializeCameras},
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
		const std::string_view name = Strings::TrimAsciiWhitespace(header.substr(1, header.size() - 2));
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

		const Strings::SectionedTextLine token = Strings::ReadSectionedTextLine(line);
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
		if (level.name.empty())
		{
			throw Diagnostics::Error("Level has no name.");
		}
		ValidateCameras(level);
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
			reader.Level.sourcePath = sourcePath;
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
		for (const LevelSection& section : kSections)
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
		const bool bHasReference = sky && !sky->image.texturePath.empty();
		if (bHasReference && !Filesystem::ResolveCookedTexturePath(sky->image.texturePath))
		{
			throw Diagnostics::Error("Cooked level sky texture is unavailable: " + sky->image.texturePath);
		}
	}
}
