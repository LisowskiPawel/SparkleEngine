// Loads the project's level catalog and records which levels are selected for cooking.

#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <nlohmann/json.hpp>

#include <format>
#include <utility>

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RequiredSourceAnimation, sourceIndex, name, channelCount)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ProjectLevelCatalogEntry, id, displayName, description, sceneSourcePath, thumbnailPath, sourcePageUrl, assetPackId, requiredAnimation, bSelected)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
	ProjectAssetPack,
	id,
	displayName,
	rootPath,
	extractionPath,
	requiredRelativePath,
	sourceUrl,
	sourcePageUrl,
	sourceFilesManifestPath,
	archiveName,
	archiveSha256,
	license,
	archiveBytes)

static constexpr std::size_t kMaximumCatalogBytes = 1024 * 1024;

static void RequireKnownFields(const nlohmann::json& entry, const nlohmann::json& known)
{
	for (const auto& field : entry.items())
	{
		if (!known.contains(field.key()))
		{
			throw Diagnostics::Error(std::format("Unsupported catalog field '{}'.", field.key()));
		}
	}
}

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

static void ReadLevels(const nlohmann::json& entries, const std::filesystem::path& root, ProjectLevelCatalog& catalog)
{
	for (const auto& entry : entries)
	{
		auto level = entry.get<ProjectLevelCatalogEntry>();
		RequireKnownFields(entry, level);
		ResolveProjectPath(level.sceneSourcePath, root);
		ResolveProjectPath(level.thumbnailPath, root);
		catalog.levels.push_back(std::move(level));
	}
}

static void ReadAssetPacks(const nlohmann::json& entries, const std::filesystem::path& root, ProjectLevelCatalog& catalog)
{
	for (const auto& entry : entries)
	{
		auto pack = entry.get<ProjectAssetPack>();
		RequireKnownFields(entry, pack);
		ResolveProjectPath(pack.rootPath, root);
		ResolveProjectPath(pack.extractionPath, root);
		ResolveProjectPath(pack.sourceFilesManifestPath, root);
		if (!catalog.assetPacks.try_emplace(pack.id, pack).second)
		{
			throw Diagnostics::Error(std::format("Asset pack identity '{}' is duplicated.", pack.id));
		}
	}
}

static ProjectLevelCatalog ReadCatalog(const nlohmann::json& document, const std::filesystem::path& root)
{
	ProjectLevelCatalog catalog;
	ReadLevels(document.at("levels"), root, catalog);
	ReadAssetPacks(document.at("assetPacks"), root, catalog);
	ValidateProjectLevelCatalog(catalog, root);
	return catalog;
}

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot)
{
	const auto root = Paths::Normalize(projectRoot);
	const auto path = root / kProjectLevelCatalogFile;
	try
	{
		const auto text = Files::ReadFileText(path, kMaximumCatalogBytes);
		const auto document = nlohmann::json::parse(text);
		return ReadCatalog(document, root);
	}
	catch (const std::exception& failure)
	{
		throw Diagnostics::Error(std::format("Project level catalog '{}': {}", path.string(), failure.what()));
	}
}

void SelectProjectLevelForCooking(const std::filesystem::path& projectRoot, std::string_view levelId)
{
	const auto catalog = LoadProjectLevelCatalog(projectRoot);
	const auto& level = catalog.GetLevel(levelId);
	if (const auto missing = catalog.FindMissingLevelSourceInput(level))
	{
		throw Diagnostics::Error("Missing required source input: " + missing->string());
	}
	if (!level.bSelected)
	{
		const auto path = projectRoot / kProjectLevelCatalogFile;
		const auto text = Files::ReadFileText(path, kMaximumCatalogBytes);
		const auto levelIndex = static_cast<std::size_t>(&level - catalog.levels.data());
		auto document = nlohmann::ordered_json::parse(text);
		document["levels"][levelIndex]["bSelected"] = true;
		Files::WriteFileTextAtomic(path, document.dump(1, '\t') + '\n');
	}
}
