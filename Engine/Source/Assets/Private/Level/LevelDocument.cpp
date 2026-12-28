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
			const bool bHasLevelDocument = entry.is_directory() && std::filesystem::is_regular_file(path);
			if (bHasLevelDocument)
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

		const bool bInvalidName = !name.empty() && !Paths::IsSceneAssetName(name);
		if (bInvalidName)
		{
			throw Diagnostics::Error("SceneAsset must be a single relative asset name without a file extension.");
		}

		sceneAsset = std::move(name);
	}

	static void SerializeLevel(LevelArchive& archive, LevelDesc& level)
	{
		archive.Serialize("Name", level.Name);
		SerializeSceneAsset(archive, level.SceneAsset);
		archive.Serialize("ActiveCamera", level.ActiveCamera);

		const bool bSerializeCameraImport = archive.IsLoading() || !level.bImportSceneCameras;
		if (bSerializeCameraImport)
		{
			archive.Serialize("ImportSceneCameras", level.bImportSceneCameras);
		}

		const bool bSerializeLightImport = archive.IsLoading() || !level.bImportSceneLights;
		if (bSerializeLightImport)
		{
			archive.Serialize("ImportSceneLights", level.bImportSceneLights);
		}
	}

	static void SerializeSky(LevelArchive& archive, LevelDesc& level)
	{
		const bool bSkipSky = !archive.IsLoading() && !level.Sky;
		if (bSkipSky)
		{
			return;
		}

		SceneSkyDesc& sky = level.Sky ? *level.Sky : level.Sky.emplace();
		archive.Serialize("Enabled", sky.bEnabled);
		archive.Serialize("Color", sky.Color);
		archive.Serialize("Luminance", sky.Image.Luminance);
		archive.Serialize("RotationRadians", sky.RotationRadians);
		archive.Serialize("Texture", sky.Image.TexturePath);

		const bool bInvalidSkyTexture = !sky.Image.TexturePath.empty() && !Filesystem::IsCookedTextureReference(sky.Image.TexturePath);
		if (bInvalidSkyTexture)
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
		const bool bInvalidSection = section == kSections.end() || !m_seenSections.emplace(name).second;
		if (bInvalidSection)
		{
			const std::string message = std::format("Unsupported or duplicate level section '{}'.", name);
			throw Diagnostics::Error(message);
		}

		m_section = &*section;
		m_seenFields.clear();
	}

	void LevelReader::ReadField(std::string_view key, std::string_view value)
	{
		const bool bHasSection = static_cast<bool>(m_section);
		if (!bHasSection)
		{
			throw Diagnostics::Error("Level field appears outside a supported section.");
		}

		const bool bEmplace = static_cast<bool>(m_seenFields.emplace(key).second);
		if (!bEmplace)
		{
			const std::string message = std::format("Duplicate level field '{}'.", key);
			throw Diagnostics::Error(message);
		}

		LevelArchive archive(key, value);
		m_section->Serialize(archive, Level);
		const bool bIsFieldRecognized = archive.IsFieldRecognized();
		if (!bIsFieldRecognized)
		{
			const std::string message = std::format("Unsupported field '{}' in level section '{}'.", key, m_section->Name);
			throw Diagnostics::Error(message);
		}
	}

	void LevelReader::ReadLine(std::string_view line)
	{
		constexpr std::size_t MaximumLineBytes = 64u * 1024u;
		const bool bInvalidLine = line.size() > MaximumLineBytes || line.find('\0') != std::string_view::npos;
		if (bInvalidLine)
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
		const bool bNameEmpty = level.Name.empty();
		if (bNameEmpty)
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
			const bool bTextSizeAboveLimit = text.size() > MaximumLevelBytes;
			if (bTextSizeAboveLimit)
			{
				throw Diagnostics::Error("Level document exceeds its text limit.");
			}

			for (const auto line : text | std::views::split('\n'))
			{
				++lineNumber;
				reader.ReadLine(std::string_view(line.begin(), line.end()));
			}

			ValidateLevel(reader.Level);
			reader.Level.SourcePath = sourcePath;
		}
		catch (const Diagnostics::Error& error)
		{
			const auto& nativeSourcePath = sourcePath.native();
			const std::string sourcePathText = Strings::ToNarrow(nativeSourcePath);
			const char* reason = error.what();
			const std::string message = std::format("{} ({}:{})", reason, sourcePathText, lineNumber);
			throw Diagnostics::Error(message);
		}

		return std::move(reader.Level);
	}

	LevelDesc ReadLevelDescription(const std::filesystem::path& sourcePath)
	{
		const std::string text = Files::ReadFileText(sourcePath, MaximumLevelBytes);
		auto levelDescription = ReadLevelDescription(text, sourcePath);
		return levelDescription;
	}

	std::string WriteLevelDescription(LevelDesc level)
	{
		std::string output;
		for (const LevelSection& section : kSections)
		{
			std::string fields;
			LevelArchive archive(fields);
			section.Serialize(archive, level);
			const bool bFieldsEmpty = fields.empty();
			if (!bFieldsEmpty)
			{
				output += std::format("[{}]\n{}\n", section.Name, fields);
			}
		}

		return output;
	}

	void ValidateSkyTexture(const std::optional<SceneSkyDesc>& sky)
	{
		const bool bHasReference = sky && !sky->Image.TexturePath.empty();
		const bool bMissingSkyTexture = bHasReference && !Filesystem::ResolveCookedTexturePath(sky->Image.TexturePath);
		if (bMissingSkyTexture)
		{
			throw Diagnostics::Error("Cooked level sky texture is unavailable: " + sky->Image.TexturePath);
		}
	}
}
