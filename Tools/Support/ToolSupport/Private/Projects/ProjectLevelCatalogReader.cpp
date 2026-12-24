#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <format>
#include <limits>
#include <ranges>
#include <unordered_map>
#include <utility>

namespace ProjectCatalogReading
{
	static constexpr std::size_t MaximumCatalogBytes = 1024 * 1024;

	using SectionFields = std::unordered_map<std::string_view, std::string_view>;

	struct CatalogRead final
	{
		ProjectLevelCatalog Catalog;
		std::string_view SelectedField;
	};

	static std::string TakeField(SectionFields& fields, std::string_view key, bool bRequired = false)
	{
		const auto field = fields.extract(key);
		if (field.empty() && bRequired)
		{
			throw Diagnostics::Error(std::format("Catalog section is missing required field '{}'.", key));
		}
		return field.empty() ? std::string{} : Strings::UnquoteCopy(field.mapped());
	}

	static std::filesystem::path ReadProjectPath(const std::filesystem::path& projectRoot, const std::filesystem::path& path)
	{
		if (path.empty())
		{
			return {};
		}
		const auto resolved = (projectRoot / path).lexically_normal();
		if (!Paths::IsUnderRoot(resolved, projectRoot))
		{
			throw Diagnostics::Error(std::format("Catalog path must remain below the project root: '{}'.", resolved.string()));
		}
		return resolved;
	}

	static std::uintmax_t ReadCatalogCount(std::string_view text, std::string_view field)
	{
		std::uintmax_t bytes = 0;
		const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), bytes);
		if (error != std::errc() || end != text.data() + text.size())
		{
			throw Diagnostics::Error(std::format("Invalid catalog count '{}' for '{}'.", text, field));
		}
		return bytes;
	}

	static ProjectLevelCatalogEntry ReadLevel(SectionFields& fields, const std::filesystem::path& projectRoot)
	{
		ProjectLevelCatalogEntry level{
			.id = TakeField(fields, "Id", true),
			.displayName = TakeField(fields, "DisplayName"),
			.description = TakeField(fields, "Description"),
			.sceneSourcePath = ReadProjectPath(projectRoot, TakeField(fields, "SceneSource")),
			.thumbnailPath = ReadProjectPath(projectRoot, TakeField(fields, "Thumbnail")),
			.sourcePageUrl = TakeField(fields, "SourcePage"),
			.assetPackId = TakeField(fields, "AssetPack")
		};

		if (fields.contains("AnimationIndex"))
		{
			const auto index = ReadCatalogCount(TakeField(fields, "AnimationIndex", true), "AnimationIndex");
			const auto count = ReadCatalogCount(TakeField(fields, "AnimationChannelCount", true), "AnimationChannelCount");
			const bool bIndexTooLarge = index > (std::numeric_limits<std::uint32_t>::max)();
			const bool bCountInvalid = count == 0 || count > (std::numeric_limits<std::size_t>::max)();
			if (bIndexTooLarge || bCountInvalid || level.sceneSourcePath.empty())
			{
				throw Diagnostics::Error("Animation selection requires a scene source, valid source index and positive channel count.");
			}
			level.requiredAnimation = RequiredSourceAnimation{
				.sourceIndex = static_cast<std::uint32_t>(index),
				.name = TakeField(fields, "AnimationName"),
				.channelCount = static_cast<std::size_t>(count)
			};
		}
		const auto selected = TakeField(fields, "Selected", true);
		if (!Strings::TryParseBool(selected, level.bSelected))
		{
			throw Diagnostics::Error(std::format("Invalid catalog boolean value '{}'.", selected));
		}
		return level;
	}

	static ProjectAssetPack ReadAssetPack(SectionFields& fields, const std::filesystem::path& root)
	{
		ProjectAssetPack pack{
			.id = TakeField(fields, "Id", true),
			.displayName = TakeField(fields, "DisplayName", true),
			.rootPath = ReadProjectPath(root, TakeField(fields, "Root", true)),
			.extractionPath = ReadProjectPath(root, TakeField(fields, "ExtractRoot", true)),
			.requiredRelativePath = std::filesystem::path(TakeField(fields, "Required", true)).lexically_normal(),
			.sourceUrl = TakeField(fields, "SourceUrl"),
			.sourcePageUrl = TakeField(fields, "SourcePage"),
			.sourceFilesManifestPath = ReadProjectPath(root, TakeField(fields, "SourceFiles")),
			.archiveName = TakeField(fields, "Archive"),
			.archiveSha256 = TakeField(fields, "ArchiveSha256"),
			.license = TakeField(fields, "License")
		};

		if (fields.contains("ArchiveBytes"))
		{
			pack.archiveBytes = ReadCatalogCount(TakeField(fields, "ArchiveBytes"), "ArchiveBytes");
		}
		return pack;
	}

	static void FinishSection(std::string_view section, SectionFields& fields, const std::filesystem::path& root, std::string_view levelId, CatalogRead& read)
	{
		if (section == "[Level]")
		{
			// The raw view keeps the field position for an in-place selection edit.
			const auto selected = fields["Selected"];
			auto level = ReadLevel(fields, root);
			if (level.id == levelId)
			{
				read.SelectedField = selected;
			}
			read.Catalog.levels.push_back(std::move(level));
		}
		else if (section == "[AssetPack]")
		{
			auto pack = ReadAssetPack(fields, root);
			const std::string id = pack.id;
			if (!read.Catalog.assetPacks.try_emplace(id, std::move(pack)).second)
			{
				throw Diagnostics::Error(std::format("Asset pack identity '{}' is duplicated.", id));
			}
		}

		if (!fields.empty())
		{
			throw Diagnostics::Error(std::format("Unsupported catalog field '{}'.", fields.begin()->first));
		}
	}

	static CatalogRead ReadCatalog(const std::filesystem::path& root, std::string_view text, std::string_view levelId = {})
	{
		CatalogRead result;
		std::string_view section;
		SectionFields fields;
		std::size_t lineNumber = 0;
		try
		{
			for (const auto raw : text | std::views::split('\n'))
			{
				++lineNumber;
				const auto token = Strings::ReadSectionedTextLine(std::string_view(raw.begin(), raw.end()));
				using enum Strings::SectionedTextLineKind;
				if (token.Kind == Ignored)
				{
					continue;
				}
				if (token.Kind == Section)
				{
					FinishSection(section, fields, root, levelId, result);
					if (token.Key != "[Level]" && token.Key != "[AssetPack]")
					{
						throw Diagnostics::Error(std::format("Unsupported catalog section '{}'.", token.Key));
					}
					section = token.Key;
					continue;
				}

				const bool bHasField = token.Kind == Field && !token.Key.empty();
				if (!bHasField || section.empty())
				{
					throw Diagnostics::Error("Expected a catalog field inside a section.");
				}
				if (!fields.try_emplace(token.Key, token.Value).second)
				{
					throw Diagnostics::Error(std::format("Catalog section repeats field '{}'.", token.Key));
				}
			}
			FinishSection(section, fields, root, levelId, result);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Line {}: {}", lineNumber, error.what()));
		}

		ValidateProjectLevelCatalog(result.Catalog, root);
		return result;
	}
}

using namespace ProjectCatalogReading;

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot)
{
	const auto root = Paths::Normalize(projectRoot);
	const auto path = root / "Levels.catalog";
	try
	{
		return ReadCatalog(root, Files::ReadFileText(path, MaximumCatalogBytes)).Catalog;
	}
	catch (const Diagnostics::Error& failure)
	{
		throw Diagnostics::Error(std::format("Project level catalog '{}': {}", path.string(), failure.what()));
	}
}

void SelectProjectLevelForCooking(const std::filesystem::path& projectRoot, std::string_view levelId)
{
	const auto root = Paths::Normalize(projectRoot);
	const auto path = root / "Levels.catalog";
	auto text = Files::ReadFileText(path, MaximumCatalogBytes);
	const auto [catalog, selected] = ReadCatalog(root, text, levelId);
	const auto& level = catalog.GetLevel(levelId);
	if (const auto missing = catalog.FindMissingLevelSourceInput(level))
	{
		throw Diagnostics::Error("Missing required source input: " + missing->string());
	}
	if (!level.bSelected)
	{
		text.replace(static_cast<std::size_t>(selected.data() - text.data()), selected.size(), "true");
		Files::WriteFileTextAtomic(path, text);
	}
}
