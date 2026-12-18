#include "Projects/ProjectLevelCatalogValidator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <format>
#include <unordered_set>

static bool IsSafeCatalogIdentifier(std::string_view value) noexcept
{
	return !value.empty()
	    && std::all_of(
	        value.begin(),
	        value.end(),
	        [](unsigned char character)
	        { return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') || character == '-' || character == '_'; });
}

static bool IsSha256(std::string_view value) noexcept
{
	return value.size() == 64 && std::all_of(value.begin(), value.end(), [](unsigned char character) { return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f'); });
}

static void AdmitLevel(ProjectLevelCatalogEntry& level, const std::filesystem::path& projectRoot)
{
	if (!IsSafeCatalogIdentifier(level.id))
	{
		throw Diagnostics::Error(std::format("Catalog level '{}' has an unsafe identity.", level.id));
	}
	const auto levelsRoot = projectRoot / "Levels";
	level.sourcePath = levelsRoot / (level.id + ".level");
	if (!Paths::IsUnderRoot(levelsRoot, projectRoot) || !Paths::IsUnderRoot(level.sourcePath, levelsRoot))
	{
		throw Diagnostics::Error(std::format("Catalog level '{}' definition escapes the project Levels directory.", level.id));
	}
	if (!level.sceneSourcePath.empty() && !Paths::IsUnderRoot(level.sceneSourcePath, projectRoot / "Assets" / "Meshes"))
	{
		throw Diagnostics::Error(std::format("Catalog level '{}' SceneSource must remain under Assets/Meshes.", level.id));
	}
}

static void ValidateAssetPackIdentity(const ProjectAssetPack& pack)
{
	if (!IsSafeCatalogIdentifier(pack.id))
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' has an unsafe identity.", pack.id));
	}
}

static void ValidateAssetPackPaths(const ProjectAssetPack& pack, const std::filesystem::path& projectRoot)
{
	if (pack.rootPath.empty())
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' has no content root.", pack.id));
	}
	const bool bRequiredEmpty = pack.requiredRelativePath.empty() || pack.requiredRelativePath == ".";
	const bool bRooted = pack.requiredRelativePath.has_root_name() || pack.requiredRelativePath.has_root_directory();
	const bool bInvalidRoot = bRequiredEmpty || bRooted;
	const bool bAbsoluteOrParent = pack.requiredRelativePath.is_absolute() || pack.requiredRelativePath.generic_string().starts_with("..");
	if (bInvalidRoot || bAbsoluteOrParent)
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' has an unsafe required path.", pack.id));
	}
	if (!pack.extractionPath.empty())
	{
		const auto extraction = Paths::TryMakeRelativeUnderRoot(pack.extractionPath, projectRoot);
		if (!extraction || *extraction == "." || !Paths::IsUnderRoot(pack.rootPath, pack.extractionPath))
		{
			throw Diagnostics::Error(std::format("Asset pack '{}' needs an owned extraction directory below the project.", pack.id));
		}
	}
}

static void ValidateArchivePayload(const ProjectAssetPack& pack)
{
	const bool bNameOrSizeMissing = pack.archiveName.empty() || pack.archiveBytes == 0;
	if (bNameOrSizeMissing || pack.archiveSha256.empty())
	{
		throw Diagnostics::Error(std::format("Downloadable asset pack '{}' has incomplete acquisition metadata.", pack.id));
	}
	if (!IsSha256(pack.archiveSha256))
	{
		throw Diagnostics::Error(std::format("Downloadable asset pack '{}' has an invalid SHA-256 digest.", pack.id));
	}
	const std::filesystem::path name(pack.archiveName);
	const bool bDot = name == "." || name == "..";
	const bool bRooted = name.has_root_name() || name.has_root_directory();
	const bool bInvalidRoot = bDot || bRooted;
	if (bInvalidRoot || name.filename() != name)
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' archive name must not contain a path.", pack.id));
	}
}

static void ValidateLooseFilePayload(const ProjectAssetPack& pack)
{
	const bool bArchiveSpecified = !pack.archiveName.empty() || pack.archiveBytes != 0;
	const bool bArchiveMetadata = bArchiveSpecified || !pack.archiveSha256.empty();
	if (bArchiveMetadata)
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' must choose either a file manifest or an archive payload.", pack.id));
	}
	const bool bDirectoryUrl = pack.sourceUrl.ends_with('/');
	if (!bDirectoryUrl || pack.requiredRelativePath != ".sparkle-acquisition.txt")
	{
		throw Diagnostics::Error(std::format("Loose-file asset pack '{}' needs a source directory URL and acquisition receipt.", pack.id));
	}
}

static void ValidateAssetPackAcquisition(const ProjectAssetPack& pack)
{
	if (pack.sourceUrl.empty())
	{
		const bool bArchiveSpecified = !pack.archiveName.empty() || pack.archiveBytes != 0;
		const bool bArchiveMetadata = bArchiveSpecified || !pack.archiveSha256.empty();
		const bool bOwnsPayload = !pack.extractionPath.empty() || !pack.sourceFilesManifestPath.empty();
		if (bArchiveMetadata || bOwnsPayload)
		{
			throw Diagnostics::Error(std::format("Manual asset pack '{}' may only declare its required input and source page.", pack.id));
		}
		return;
	}
	if (!pack.sourceUrl.starts_with("https://") || pack.extractionPath.empty())
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' needs an HTTPS source URL and an extraction root.", pack.id));
	}
	if (pack.sourcePageUrl.empty() || pack.license.empty())
	{
		throw Diagnostics::Error(std::format("Asset pack '{}' needs a source page and license for its acquisition receipt.", pack.id));
	}
	if (pack.sourceFilesManifestPath.empty())
	{
		ValidateArchivePayload(pack);
	}
	else
	{
		ValidateLooseFilePayload(pack);
	}
}

static void ValidateExtractionOwnership(const ProjectLevelCatalog& catalog, const ProjectAssetPack& pack)
{
	if (pack.extractionPath.empty())
	{
		return;
	}
	for (const auto& [id, other] : catalog.assetPacks)
	{
		if (id == pack.id)
		{
			continue;
		}
		const auto& otherRoot = other.extractionPath.empty() ? other.rootPath : other.extractionPath;
		const bool bOverlappingRoots = Paths::IsUnderRoot(otherRoot, pack.extractionPath) || Paths::IsUnderRoot(pack.extractionPath, otherRoot);
		if (bOverlappingRoots)
		{
			throw Diagnostics::Error(std::format("Asset packs '{}' and '{}' have overlapping content ownership.", pack.id, id));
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
	for (ProjectLevelCatalogEntry& level : catalog.levels)
	{
		AdmitLevel(level, projectRoot);
		if (!levelIds.insert(level.id).second)
		{
			throw Diagnostics::Error(std::format("Catalog level identity '{}' is duplicated.", level.id));
		}
		if (!level.assetPackId.empty() && !catalog.assetPacks.contains(level.assetPackId))
		{
			throw Diagnostics::Error(std::format("Catalog level '{}' references unknown asset pack '{}'.", level.id, level.assetPackId));
		}
	}

	std::unordered_set<std::string_view> archiveNames;
	for (const auto& [packId, pack] : catalog.assetPacks)
	{
		ValidateAssetPackIdentity(pack);
		ValidateAssetPackPaths(pack, projectRoot);
		ValidateAssetPackAcquisition(pack);
		if (!pack.archiveName.empty() && !archiveNames.insert(pack.archiveName).second)
		{
			throw Diagnostics::Error(std::format("Downloadable asset pack archive name '{}' is duplicated.", pack.archiveName));
		}
	}

	for (const auto& [packId, pack] : catalog.assetPacks)
	{
		ValidateExtractionOwnership(catalog, pack);
	}
}
