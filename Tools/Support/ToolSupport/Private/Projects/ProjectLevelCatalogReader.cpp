#include "Projects/ProjectLevelCatalogReader.h"
#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <format>
#include <fstream>
#include <istream>
#include <span>
#include <sstream>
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
	std::ifstream input(catalogPath);
	if (!input.is_open())
	{
		throw Diagnostics::Error("Project level catalog was not found: " + catalogPath.string());
	}

	try
	{
		ProjectLevelCatalog catalog = ProjectLevelCatalogReader::Parse(normalizedRoot, input);
		if (input.bad())
		{
			throw Diagnostics::Error("Project level catalog could not be read.");
		}

		return catalog;
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::format("Project level catalog '{}': {}", catalogPath.string(), error.what()));
	}
}

ProjectLevelCatalog ParseProjectLevelCatalog(const std::filesystem::path& projectRoot, std::string_view text)
{
	const std::filesystem::path normalizedRoot = Paths::Normalize(projectRoot);
	std::istringstream input{std::string(text)};
	return ProjectLevelCatalogReader::Parse(normalizedRoot, input);
}

ProjectLevelCatalog ProjectLevelCatalogReader::Parse(const std::filesystem::path& projectRoot, std::istream& input)
{
	ProjectLevelCatalogReader reader(projectRoot);
	reader.ReadCatalog(input);
	ValidateProjectLevelCatalog(reader.m_catalog, reader.m_projectRoot);
	return std::move(reader.m_catalog);
}

ProjectLevelCatalogReader::ProjectLevelCatalogReader(const std::filesystem::path& projectRoot) noexcept :
    m_projectRoot(projectRoot)
{
}

void ProjectLevelCatalogReader::ReadCatalog(std::istream& input)
{
	for (std::string line; std::getline(input, line);)
	{
		++m_lineNumber;
		try
		{
			ParseLine(std::move(line));
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Line {}: {}", m_lineNumber, error.what()));
		}
	}
	ValidateCurrentSection();
}

void ProjectLevelCatalogReader::ParseLine(std::string line)
{
	line = Strings::TrimCopy(line);
	if (line.empty() || line.front() == '#' || line.front() == ';')
	{
		return;
	}

	if (line == "[Level]")
	{
		BeginLevel();
		return;
	}
	if (line == "[AssetPack]")
	{
		BeginAssetPack();
		return;
	}
	if (line.front() == '[' && line.back() == ']')
	{
		throw Diagnostics::Error(std::format("Unsupported catalog section '{}'.", line));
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
	const bool bRepeatable = m_section == Section::Level && key == "SceneSource";
	if (!bRepeatable && !m_sectionFields.emplace(key).second)
	{
		throw Diagnostics::Error(std::format("Catalog section repeats field '{}'.", key));
	}

	if (m_section == Section::Level && m_currentLevel != nullptr)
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

void ProjectLevelCatalogReader::BeginLevel()
{
	ValidateCurrentSection();
	m_section = Section::Level;
	m_currentLevel = &m_catalog.levels.emplace_back();
	m_currentPack = nullptr;
	m_sectionFields.clear();
}

void ProjectLevelCatalogReader::BeginAssetPack()
{
	ValidateCurrentSection();
	m_section = Section::AssetPack;
	m_currentLevel = nullptr;
	m_currentPack = nullptr;
	m_sectionFields.clear();
}

void ProjectLevelCatalogReader::ParseLevelField(std::string_view key, std::string_view value)
{
	auto& level = *m_currentLevel;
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

	if (key == "Source")
	{
		level.sourcePath = ResolveProjectPath(value);
	}
	else if (key == "SceneSource")
	{
		const std::filesystem::path path(Strings::UnquoteCopy(value));
		if (path.has_root_path() || !path.has_extension())
		{
			throw Diagnostics::Error("SceneSource requires a project-relative file path with an extension.");
		}
		level.sceneSourcePaths.push_back((m_projectRoot / path).lexically_normal());
	}
	else if (key == "Thumbnail")
	{
		level.thumbnailPath = ResolveProjectPath(value);
	}
	else if (key == "ReleaseSupported")
	{
		level.bReleaseSupported = ParseBool(value);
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
	    {"Parent", pack.parentPackId},
	    {"SourceUrl", pack.sourceUrl},
	    {"SourcePage", pack.sourcePageUrl},
	    {"Archive", pack.archiveName},
	    {"ArchiveSha256", pack.archiveSha256},
	    {"Version", pack.version},
	    {"License", pack.license},
	    {"GameBlocker", pack.gameBlocker},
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
	else if (key == "External")
	{
		pack.bExternal = ParseBool(value);
	}
	else if (key == "DownloadSupported")
	{
		pack.bDownloadSupported = ParseBool(value);
	}
	else if (key == "GameSupported")
	{
		pack.bGameSupported = ParseBool(value);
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
		requireField("Source");
		requireField("Selected");
		requireField("ReleaseSupported");
	}
	else if (m_section == Section::AssetPack)
	{
		requireField("Id");
		requireField("DisplayName");
		requireField("Root");
		requireField("Required");
		requireField("External");
		requireField("DownloadSupported");
		requireField("GameSupported");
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
