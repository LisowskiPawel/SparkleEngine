#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <charconv>
#include <format>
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
		std::vector<std::string_view> SelectionValues;
	};

	static std::string_view TakeField(SectionFields& fields, std::string_view key)
	{
		const auto field = fields.extract(key);
		return field.empty() ? std::string_view{} : field.mapped();
	}

	static std::string_view TakeRequiredField(SectionFields& fields, std::string_view key)
	{
		const auto field = fields.extract(key);
		if (field.empty())
		{
			throw Diagnostics::Error(std::format("Catalog section is missing required field '{}'.", key));
		}
		return field.mapped();
	}

	static std::filesystem::path ReadProjectPath(const std::filesystem::path& projectRoot, std::string_view value)
	{
		const std::filesystem::path path(Strings::UnquoteCopy(value));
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

	static std::uintmax_t ReadArchiveBytes(std::string_view value)
	{
		const auto text = Strings::UnquoteCopy(value);
		std::uintmax_t bytes = 0;
		const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), bytes);
		if (error != std::errc() || end != text.data() + text.size())
		{
			throw Diagnostics::Error(std::format("Invalid catalog byte count '{}'.", value));
		}
		return bytes;
	}

	static ProjectLevelCatalogEntry ReadLevel(SectionFields& fields, const std::filesystem::path& projectRoot, std::string_view selected)
	{
		ProjectLevelCatalogEntry level{
		    .id = Strings::UnquoteCopy(TakeRequiredField(fields, "Id")),
		    .displayName = Strings::UnquoteCopy(TakeField(fields, "DisplayName")),
		    .description = Strings::UnquoteCopy(TakeField(fields, "Description")),
		    .thumbnailPath = ReadProjectPath(projectRoot, TakeField(fields, "Thumbnail")),
		    .sourcePageUrl = Strings::UnquoteCopy(TakeField(fields, "SourcePage")),
		    .assetPackId = Strings::UnquoteCopy(TakeField(fields, "AssetPack"))};

		if (fields.contains("SceneSource"))
		{
			const std::filesystem::path path(Strings::UnquoteCopy(TakeField(fields, "SceneSource")));
			if (path.has_root_path() || !path.has_extension())
			{
				throw Diagnostics::Error("SceneSource requires a project-relative file path with an extension.");
			}
			level.sceneSourcePath = (projectRoot / path).lexically_normal();
		}
		if (!Strings::TryParseBool(selected, level.bSelected))
		{
			throw Diagnostics::Error(std::format("Invalid catalog boolean value '{}'.", selected));
		}
		return level;
	}

	static ProjectAssetPack ReadAssetPack(SectionFields& fields, const std::filesystem::path& root)
	{
		ProjectAssetPack pack{
		    .id = Strings::UnquoteCopy(TakeRequiredField(fields, "Id")),
		    .displayName = Strings::UnquoteCopy(TakeRequiredField(fields, "DisplayName")),
		    .rootPath = ReadProjectPath(root, TakeRequiredField(fields, "Root")),
		    .extractionPath = ReadProjectPath(root, TakeRequiredField(fields, "ExtractRoot")),
		    .requiredRelativePath = std::filesystem::path(Strings::UnquoteCopy(TakeRequiredField(fields, "Required"))).lexically_normal(),
		    .sourceUrl = Strings::UnquoteCopy(TakeField(fields, "SourceUrl")),
		    .sourcePageUrl = Strings::UnquoteCopy(TakeField(fields, "SourcePage")),
		    .sourceFilesManifestPath = ReadProjectPath(root, TakeField(fields, "SourceFiles")),
		    .archiveName = Strings::UnquoteCopy(TakeField(fields, "Archive")),
		    .archiveSha256 = Strings::UnquoteCopy(TakeField(fields, "ArchiveSha256")),
		    .license = Strings::UnquoteCopy(TakeField(fields, "License"))};

		if (fields.contains("ArchiveBytes"))
		{
			pack.archiveBytes = ReadArchiveBytes(TakeField(fields, "ArchiveBytes"));
		}
		return pack;
	}

	static void FinishSection(std::string_view section, SectionFields& fields, const std::filesystem::path& root, CatalogRead& read)
	{
		if (section == "[Level]")
		{
			const auto selected = TakeRequiredField(fields, "Selected");
			read.Catalog.levels.push_back(ReadLevel(fields, root, selected));
			read.SelectionValues.push_back(selected);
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

	static void ReadCatalogField(std::string_view line, std::string_view section, SectionFields& fields)
	{
		std::string_view key;
		std::string_view value;
		const bool bSplitField = Strings::TrySplitKeyValue(line, '=', key, value);
		const bool bHasField = bSplitField && !key.empty();
		if (!bHasField || section.empty())
		{
			throw Diagnostics::Error("Expected a catalog field inside a section.");
		}
		const bool bInserted = fields.try_emplace(key, value).second;
		if (!bInserted)
		{
			throw Diagnostics::Error(std::format("Catalog section repeats field '{}'.", key));
		}
	}

	static void ReadCatalogLine(std::string_view line, std::string_view& section, SectionFields& fields, const std::filesystem::path& root, CatalogRead& result)
	{
		if (line.empty())
		{
			return;
		}
		const bool bComment = line.front() == '#' || line.front() == ';';
		if (bComment)
		{
			return;
		}
		const bool bSection = line.starts_with('[') && line.ends_with(']');
		if (!bSection)
		{
			ReadCatalogField(line, section, fields);
			return;
		}

		FinishSection(section, fields, root, result);
		const bool bKnownSection = line == "[Level]" || line == "[AssetPack]";
		if (!bKnownSection)
		{
			throw Diagnostics::Error(std::format("Unsupported catalog section '{}'.", line));
		}
		section = line;
	}

	static CatalogRead ReadCatalog(const std::filesystem::path& root, std::string_view text)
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
				const auto line = Strings::TrimAsciiWhitespace(std::string_view(raw.begin(), raw.end()));
				ReadCatalogLine(line, section, fields, root, result);
			}
			FinishSection(section, fields, root, result);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Line {}: {}", lineNumber, error.what()));
		}

		ValidateProjectLevelCatalog(result.Catalog, root);
		return result;
	}

	static bool WriteSelectedLevel(const std::filesystem::path& path, std::string& text, std::string_view selected, std::string& error)
	{
		const auto offset = static_cast<std::size_t>(selected.data() - text.data());
		constexpr std::string_view selectedValue = "true";
		if (text.size() - selected.size() + selectedValue.size() > MaximumCatalogBytes)
		{
			error = "Project level catalog exceeds its size limit.";
			return false;
		}
		text.replace(offset, selected.size(), selectedValue);
		return Files::TryWriteAllTextAtomic(path, text, error);
	}
}

using namespace ProjectCatalogReading;

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot)
{
	const auto root = Paths::Normalize(projectRoot);
	const auto path = root / "Levels.catalog";
	std::string text;
	std::string error;
	if (!Files::TryReadAllText(path, text, error, MaximumCatalogBytes))
	{
		throw Diagnostics::Error("Project level catalog could not be read: " + error);
	}
	try
	{
		return ReadCatalog(root, text).Catalog;
	}
	catch (const Diagnostics::Error& failure)
	{
		throw Diagnostics::Error(std::format("Project level catalog '{}': {}", path.string(), failure.what()));
	}
}

bool SelectProjectLevelForCooking(const std::filesystem::path& projectRoot, std::string_view levelId, std::string& error)
{
	const auto root = Paths::Normalize(projectRoot);
	const auto path = root / "Levels.catalog";
	std::string text;
	if (!Files::TryReadAllText(path, text, error, MaximumCatalogBytes))
	{
		return false;
	}

	const auto result = ReadCatalog(root, text);
	const auto& catalog = result.Catalog;
	const auto level = std::ranges::find(catalog.levels, levelId, &ProjectLevelCatalogEntry::id);
	if (level == catalog.levels.end())
	{
		error = "The selected level is missing from Levels.catalog.";
		return false;
	}
	if (const auto missing = catalog.FindMissingLevelSourceInput(*level))
	{
		error = "Missing required source input: " + missing->string();
		return false;
	}
	if (level->bSelected)
	{
		return true;
	}

	const auto index = static_cast<std::size_t>(level - catalog.levels.begin());
	return WriteSelectedLevel(path, text, result.SelectionValues[index], error);
}
