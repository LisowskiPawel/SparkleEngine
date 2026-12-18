#include "Projects/ProjectLevelCatalogReader.h"
#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <format>
#include <ranges>
#include <span>
#include <system_error>
#include <utility>

namespace ProjectLevelCatalogParsing
{
	struct TextField final
	{
		std::string_view Key;
		std::string& Value;
	};

	static bool AssignTextField(std::span<const TextField> fields, std::string_view key, std::string_view value)
	{
		for (const TextField& field : fields)
		{
			if (key == field.Key)
			{
				field.Value = Strings::UnquoteCopy(value);
				return true;
			}
		}
		return false;
	}
}

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot)
{
	const std::filesystem::path normalizedRoot = Paths::Normalize(projectRoot);
	const std::filesystem::path catalogPath = normalizedRoot / "Levels.catalog";
	std::string text;
	std::string readError;
	if (!Files::TryReadAllText(catalogPath, text, readError, MaximumProjectLevelCatalogBytes))
	{
		throw Diagnostics::Error("Project level catalog could not be read: " + readError);
	}

	try
	{
		return ProjectLevelCatalogReader::Parse(normalizedRoot, text);
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::format("Project level catalog '{}': {}", catalogPath.string(), error.what()));
	}
}

ProjectLevelCatalog ParseProjectLevelCatalog(const std::filesystem::path& projectRoot, std::string_view text)
{
	return ProjectLevelCatalogReader::Parse(Paths::Normalize(projectRoot), text);
}

ProjectLevelCatalog ProjectLevelCatalogReader::Parse(const std::filesystem::path& projectRoot, std::string_view text)
{
	if (text.size() > MaximumProjectLevelCatalogBytes)
	{
		throw Diagnostics::Error("Project level catalog exceeds its size limit.");
	}

	ProjectLevelCatalogReader reader(projectRoot);
	reader.ReadCatalog(text);
	ValidateProjectLevelCatalog(reader.m_catalog, reader.m_projectRoot);
	return std::move(reader.m_catalog);
}

ProjectLevelCatalogReader::ProjectLevelCatalogReader(const std::filesystem::path& projectRoot) noexcept :
    m_projectRoot(projectRoot)
{
}

void ProjectLevelCatalogReader::ReadCatalog(std::string_view text)
{
	std::size_t lineNumber = 0;
	for (const auto line : text | std::views::split('\n'))
	{
		++lineNumber;
		try
		{
			ParseLine(std::string_view(line.begin(), line.end()));
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Line {}: {}", lineNumber, error.what()));
		}
	}
	ValidateCurrentSection();
}

void ProjectLevelCatalogReader::ParseLine(std::string_view line)
{
	line = Strings::TrimAsciiWhitespace(line);
	if (line.empty() || line.front() == '#' || line.front() == ';')
	{
		return;
	}

	if (line.front() == '[' && line.back() == ']')
	{
		ValidateCurrentSection();
		if (line == "[Level]")
		{
			m_section = Section::Level;
			m_catalog.levels.emplace_back();
		}
		else if (line == "[AssetPack]")
		{
			m_section = Section::AssetPack;
			m_currentPack = nullptr;
		}
		else
		{
			throw Diagnostics::Error(std::format("Unsupported catalog section '{}'.", line));
		}
		m_sectionFields.clear();
		return;
	}

	std::string_view key;
	std::string_view value;
	if (!Strings::TrySplitKeyValue(line, '=', key, value))
	{
		throw Diagnostics::Error("Malformed catalog field.");
	}
	if (key.empty())
	{
		throw Diagnostics::Error("Catalog field name is empty.");
	}
	if (!m_sectionFields.emplace(key).second)
	{
		throw Diagnostics::Error(std::format("Catalog section repeats field '{}'.", key));
	}

	if (m_section == Section::Level)
	{
		ParseLevelField(key, value);
		return;
	}
	if (m_section == Section::AssetPack)
	{
		ParseAssetPackField(key, value);
		return;
	}
	throw Diagnostics::Error("Catalog field appears outside a section.");
}

void ProjectLevelCatalogReader::ParseLevelField(std::string_view key, std::string_view value)
{
	auto& level = m_catalog.levels.back();
	const ProjectLevelCatalogParsing::TextField textFields[] = {
	    {"Id", level.id},
	    {"DisplayName", level.displayName},
	    {"Description", level.description},
	    {"SourcePage", level.sourcePageUrl},
	    {"AssetPack", level.assetPackId},
	};

	if (ProjectLevelCatalogParsing::AssignTextField(textFields, key, value))
	{
		return;
	}

	if (key == "SceneSource")
	{
		const std::filesystem::path path(Strings::UnquoteCopy(value));
		if (path.has_root_path() || !path.has_extension())
		{
			throw Diagnostics::Error("SceneSource requires a project-relative file path with an extension.");
		}
		level.sceneSourcePath = (m_projectRoot / path).lexically_normal();
	}
	else if (key == "Thumbnail")
	{
		level.thumbnailPath = ResolveProjectPath(value);
	}
	else if (key == "Selected")
	{
		level.bSelected = ParseBool(value);
	}
	else
	{
		throw Diagnostics::Error(std::format("Unsupported level catalog field '{}'.", key));
	}
}

void ProjectLevelCatalogReader::ParseAssetPackField(std::string_view key, std::string_view value)
{
	if (key == "Id")
	{
		const std::string id = Strings::UnquoteCopy(value);
		if (id.empty())
		{
			throw Diagnostics::Error("Asset pack identity is empty.");
		}
		if (m_catalog.assetPacks.contains(id))
		{
			throw Diagnostics::Error(std::format("Asset pack identity '{}' is duplicated.", id));
		}
		m_currentPack = &m_catalog.assetPacks.emplace(id, ProjectAssetPack{}).first->second;
		m_currentPack->id = id;
		return;
	}
	if (m_currentPack == nullptr)
	{
		throw Diagnostics::Error("Asset pack field appears before its identity.");
	}

	auto& pack = *m_currentPack;
	const ProjectLevelCatalogParsing::TextField textFields[] = {
	    {"DisplayName", pack.displayName},
	    {"SourceUrl", pack.sourceUrl},
	    {"SourcePage", pack.sourcePageUrl},
	    {"Archive", pack.archiveName},
	    {"ArchiveSha256", pack.archiveSha256},
	    {"License", pack.license},
	};

	if (ProjectLevelCatalogParsing::AssignTextField(textFields, key, value))
	{
		return;
	}

	if (key == "Root")
	{
		pack.rootPath = ResolveProjectPath(value);
	}
	else if (key == "ExtractRoot")
	{
		pack.extractionPath = ResolveProjectPath(value);
	}
	else if (key == "Required")
	{
		const std::filesystem::path requiredPath(Strings::UnquoteCopy(value));
		pack.requiredRelativePath = requiredPath.lexically_normal();
	}
	else if (key == "SourceFiles")
	{
		pack.sourceFilesManifestPath = ResolveProjectPath(value);
	}
	else if (key == "ArchiveBytes")
	{
		pack.archiveBytes = ParseByteCount(value);
	}
	else
	{
		throw Diagnostics::Error(std::format("Unsupported asset pack field '{}'.", key));
	}
}

void ProjectLevelCatalogReader::ValidateCurrentSection() const
{
	const auto requireField = [this](std::string_view field)
	{
		if (!m_sectionFields.contains(std::string(field)))
		{
			throw Diagnostics::Error(std::format("Catalog section is missing required field '{}'.", field));
		}
	};

	if (m_section == Section::Level)
	{
		requireField("Id");
		requireField("Selected");
	}
	else if (m_section == Section::AssetPack)
	{
		requireField("Id");
		requireField("DisplayName");
		requireField("Root");
		requireField("Required");
		requireField("ExtractRoot");
	}
}

bool ProjectLevelCatalogReader::ParseBool(std::string_view value) const
{
	bool bParsed = false;
	if (!Strings::TryParseBool(value, bParsed))
	{
		throw Diagnostics::Error(std::format("Invalid catalog boolean value '{}'.", value));
	}
	return bParsed;
}

std::uintmax_t ProjectLevelCatalogReader::ParseByteCount(std::string_view value) const
{
	const std::string text = Strings::UnquoteCopy(value);
	std::uintmax_t parsed = 0;
	const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
	if (error != std::errc() || end != text.data() + text.size())
	{
		throw Diagnostics::Error(std::format("Invalid catalog byte count '{}'.", value));
	}
	return parsed;
}

std::filesystem::path ProjectLevelCatalogReader::ResolveProjectPath(std::string_view value) const
{
	std::filesystem::path path(Strings::UnquoteCopy(value));
	if (path.empty())
	{
		return {};
	}
	if (path.is_relative())
	{
		path = m_projectRoot / path;
	}
	path = path.lexically_normal();
	if (!Paths::IsUnderRoot(path, m_projectRoot))
	{
		throw Diagnostics::Error(std::format("Catalog path must remain below the project root: '{}'.", path.string()));
	}
	return path;
}
