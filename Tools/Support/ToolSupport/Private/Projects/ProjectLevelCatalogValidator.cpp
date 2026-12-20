#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <unordered_set>

static bool IsSafeCatalogIdentifier(std::string_view value) noexcept
{
	return !value.empty()
		&& std::all_of(
			value.begin(),
			value.end(),
			[](unsigned char character)
			{
				return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') || character == '-' || character == '_';
			});
}

static bool IsSha256(std::string_view value) noexcept
{
	return value.size() == 64 && std::all_of(value.begin(), value.end(), [](unsigned char character) { return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f'); });
}

static void RequireCatalogField(bool bValid, std::string_view id, std::string_view requirement)
{
	if (!bValid)
	{
		throw Diagnostics::Error(std::format("Catalog entry '{}': {}.", id, requirement));
	}
}

static void AdmitLevel(ProjectLevelCatalogEntry& level, const std::filesystem::path& projectRoot)
{
	RequireCatalogField(IsSafeCatalogIdentifier(level.id), level.id, "expected a safe level identity");
	const auto levelsRoot = projectRoot / "Levels";
	level.sourcePath = levelsRoot / (level.id + ".level");
	const bool bLevelsUnderProject = Paths::IsUnderRoot(levelsRoot, projectRoot);
	const bool bSourceUnderLevels = bLevelsUnderProject && Paths::IsUnderRoot(level.sourcePath, levelsRoot);
	const bool bSceneUnderMeshes = level.sceneSourcePath.empty() || Paths::IsUnderRoot(level.sceneSourcePath, projectRoot / "Assets" / "Meshes");
	RequireCatalogField(bSourceUnderLevels, level.id, "level definition must remain under the project Levels directory");
	RequireCatalogField(bSceneUnderMeshes, level.id, "SceneSource must remain under Assets/Meshes");
}

static void ValidateAssetPackPaths(const ProjectAssetPack& pack, const std::filesystem::path& projectRoot)
{
	const auto& required = pack.requiredRelativePath;
	const bool bMissingRequiredPath = required.empty() || required == ".";
	const bool bOutsidePack = required.has_root_path() || required.native().starts_with(L"..");
	RequireCatalogField(!bMissingRequiredPath && !bOutsidePack, pack.id, "expected a safe required path");

	const auto extraction = Paths::TryMakeRelativeUnderRoot(pack.extractionPath, projectRoot);
	const bool bOwnsDirectory = extraction && *extraction != ".";
	const bool bOwnsContent = bOwnsDirectory && Paths::IsUnderRoot(pack.rootPath, pack.extractionPath);
	RequireCatalogField(bOwnsContent, pack.id, "expected a content root in an owned extraction directory below the project");
}

static void ValidateArchivePayload(const ProjectAssetPack& pack)
{
	const bool bHasArchive = !pack.archiveName.empty() && pack.archiveBytes != 0;
	RequireCatalogField(bHasArchive && IsSha256(pack.archiveSha256), pack.id, "expected an archive name, byte count and SHA-256 digest");

	const std::filesystem::path name(pack.archiveName);
	const bool bReservedName = name == "." || name == "..";
	RequireCatalogField(!bReservedName && name.filename() == name, pack.id, "archive name must be a filename");
}

static void ValidateLooseFilePayload(const ProjectAssetPack& pack)
{
	const bool bArchiveSpecified = !pack.archiveName.empty() || pack.archiveBytes != 0;
	RequireCatalogField(!bArchiveSpecified && pack.archiveSha256.empty(), pack.id, "choose either a file manifest or an archive payload");

	const bool bDirectoryUrl = pack.sourceUrl.ends_with('/');
	RequireCatalogField(bDirectoryUrl && pack.requiredRelativePath == ".sparkle-acquisition.txt", pack.id, "expected a source directory URL and acquisition receipt");
}

static void ValidateAssetPackAcquisition(const ProjectAssetPack& pack)
{
	RequireCatalogField(pack.sourceUrl.starts_with("https://"), pack.id, "expected an HTTPS source URL");
	RequireCatalogField(!pack.sourcePageUrl.empty() && !pack.license.empty(), pack.id, "expected a source page and license for the acquisition receipt");
	if (pack.sourceFilesManifestPath.empty())
	{
		ValidateArchivePayload(pack);
	}
	else
	{
		ValidateLooseFilePayload(pack);
	}
}

static void ValidateExtractionOwnership(const ProjectLevelCatalog& catalog)
{
	for (auto pack = catalog.assetPacks.begin(); pack != catalog.assetPacks.end(); ++pack)
	{
		for (auto other = std::next(pack); other != catalog.assetPacks.end(); ++other)
		{
			const auto& root = pack->second.extractionPath;
			const auto& otherRoot = other->second.extractionPath;
			if (Paths::IsUnderRoot(otherRoot, root) || Paths::IsUnderRoot(root, otherRoot))
			{
				throw Diagnostics::Error(std::format("Asset packs '{}' and '{}' have overlapping content ownership.", pack->first, other->first));
			}
		}
	}
}

void ValidateProjectLevelCatalog(ProjectLevelCatalog& catalog, const std::filesystem::path& projectRoot)
{
	if (catalog.levels.empty())
	{
		throw Diagnostics::Error("Catalog contains no levels.");
	}

	std::unordered_set<std::string_view> levelIds;
	for (auto& level : catalog.levels)
	{
		AdmitLevel(level, projectRoot);
		const bool bUnique = levelIds.insert(level.id).second;
		const bool bKnownPack = level.assetPackId.empty() || catalog.assetPacks.contains(level.assetPackId);
		RequireCatalogField(bUnique, level.id, "duplicate level identity");
		RequireCatalogField(bKnownPack, level.id, "unknown asset pack");
	}

	std::unordered_set<std::string_view> archiveNames;
	for (const auto& [id, pack] : catalog.assetPacks)
	{
		RequireCatalogField(IsSafeCatalogIdentifier(id), id, "expected a safe asset pack identity");
		ValidateAssetPackPaths(pack, projectRoot);
		ValidateAssetPackAcquisition(pack);
		const bool bUniqueArchive = pack.archiveName.empty() || archiveNames.insert(pack.archiveName).second;
		RequireCatalogField(bUniqueArchive, id, "duplicate archive name");
	}
	ValidateExtractionOwnership(catalog);
}
