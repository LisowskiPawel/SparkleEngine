// Loads the project's level catalog and records which levels are selected for cooking.

#include "ToolSupport/Public/ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <nlohmann/json.hpp>

#include <format>
#include <iterator>
#include <utility>

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RequiredSourceAnimation, sourceIndex, name, channelCount)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ProjectLevelCatalogEntry, id, displayName, description, sceneSourcePath, thumbnailPath, sourcePageUrl, assetPackId, requiredAnimation, bSelected)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
	ProjectAssetPack,
	id,
	rootPath,
	extractionPath,
	requiredRelativePath,
	sourceUrl,
	sourcePageUrl,
	sourceFilesManifestPath,
	archiveName,
	archiveSha256,
	license,
	archiveBytes,
	addOnPackId,
	prepareModule,
	preparedPath)

static void ResolveProjectPath(std::filesystem::path& path, const std::filesystem::path& projectRoot)
{
	if (path.empty())
	{
		return;
	}

	path = (projectRoot / path).lexically_normal();
	if (!Paths::IsUnderRoot(path, projectRoot))
	{
		throw Diagnostics::Error(std::format("Catalog path must remain below the project root: '{}'.", path.string()));
	}
}

// Identities become file names of levels, locks and downloads.
static void RequireSafeIdentity(std::string_view id)
{
	if (id.empty() || Paths::MakeSafePathComponent(id) != id || id.starts_with('.'))
	{
		throw Diagnostics::Error(std::format("Catalog entry '{}' needs an identity of letters, digits, '-' and '_'.", id));
	}
}

static ProjectLevelCatalogEntry ReadLevel(const nlohmann::json& entry, const std::filesystem::path& root)
{
	auto level = entry.get<ProjectLevelCatalogEntry>();
	RequireSafeIdentity(level.id);
	level.sourcePath = root / "Levels" / (level.id + ".level");
	ResolveProjectPath(level.sceneSourcePath, root);
	ResolveProjectPath(level.thumbnailPath, root);
	return level;
}

static ProjectAssetPack ReadAssetPack(const nlohmann::json& entry, const std::filesystem::path& root)
{
	auto pack = entry.get<ProjectAssetPack>();
	RequireSafeIdentity(pack.id);
	ResolveProjectPath(pack.rootPath, root);
	ResolveProjectPath(pack.extractionPath, root);
	ResolveProjectPath(pack.sourceFilesManifestPath, root);
	ResolveProjectPath(pack.preparedPath, root);
	return pack;
}

// Acquiring a pack replaces its whole extraction directory, which must not hold anything else.
static void RequireExclusiveExtraction(const ProjectLevelCatalog& catalog, const std::filesystem::path& root)
{
	for (auto pack = catalog.assetPacks.begin(); pack != catalog.assetPacks.end(); ++pack)
	{
		const std::filesystem::path& extraction = pack->second.extractionPath;
		const bool bOwnDirectory = !extraction.empty() && !Paths::IsUnderRoot(root, extraction);
		if (!bOwnDirectory || !Paths::IsUnderRoot(pack->second.GetRequiredPath(), extraction))
		{
			throw Diagnostics::Error(std::format("Asset pack '{}' needs its content in an extraction directory of its own.", pack->first));
		}
		for (auto other = std::next(pack); other != catalog.assetPacks.end(); ++other)
		{
			const std::filesystem::path& otherExtraction = other->second.extractionPath;
			if (Paths::IsUnderRoot(otherExtraction, extraction) || Paths::IsUnderRoot(extraction, otherExtraction))
			{
				throw Diagnostics::Error(std::format("Asset packs '{}' and '{}' extract into the same directory.", pack->first, other->first));
			}
		}
	}
}

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot)
{
	const std::filesystem::path root = Paths::Normalize(projectRoot);
	const std::filesystem::path path = root / kProjectLevelCatalogFile;
	try
	{
		const std::string text = Files::ReadFileText(path);
		const auto document = nlohmann::json::parse(text);
		ProjectLevelCatalog catalog;
		for (const nlohmann::json& entry : document.at("levels"))
		{
			catalog.levels.push_back(ReadLevel(entry, root));
		}
		for (const nlohmann::json& entry : document.at("assetPacks"))
		{
			ProjectAssetPack pack = ReadAssetPack(entry, root);
			catalog.assetPacks.emplace(pack.id, std::move(pack));
		}
		RequireExclusiveExtraction(catalog, root);
		return catalog;
	}
	catch (const std::exception& failure)
	{
		throw Diagnostics::Error(std::format("Project level catalog '{}': {}", path.string(), failure.what()));
	}
}

void SelectProjectLevelForCooking(const std::filesystem::path& projectRoot, std::string_view levelId)
{
	const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(projectRoot);
	const ProjectLevelCatalogEntry& level = catalog.GetLevel(levelId);
	if (const std::optional<std::filesystem::path> missing = catalog.FindMissingSource(level))
	{
		throw Diagnostics::Error("Missing required source input: " + missing->string());
	}
	if (!level.bSelected)
	{
		const std::filesystem::path path = projectRoot / kProjectLevelCatalogFile;
		const std::string text = Files::ReadFileText(path);
		const auto levelIndex = static_cast<std::size_t>(&level - catalog.levels.data());
		auto document = nlohmann::ordered_json::parse(text);
		document["levels"][levelIndex]["bSelected"] = true;
		Files::WriteFileTextAtomic(path, document.dump(1, '\t') + '\n');
	}
}
