#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct ProjectLevelCatalogEntry final
{
	std::string id;
	std::string displayName;
	std::string description;
	std::filesystem::path sourcePath;
	std::filesystem::path sceneSourcePath;
	std::filesystem::path thumbnailPath;
	std::string sourcePageUrl;
	std::string assetPackId;
	bool bSelected = false;
};

struct ProjectAssetPack final
{
	std::string id;
	std::string displayName;
	std::filesystem::path rootPath;
	std::filesystem::path extractionPath;
	std::filesystem::path requiredRelativePath;
	std::string sourceUrl;
	std::string sourcePageUrl;
	std::filesystem::path sourceFilesManifestPath;
	std::string archiveName;
	std::string archiveSha256;
	std::string license;
	std::uintmax_t archiveBytes = 0;

	std::optional<std::filesystem::path> FindMissingInput() const;
};

struct ProjectLevelCatalog final
{
	std::vector<ProjectLevelCatalogEntry> levels;
	std::map<std::string, ProjectAssetPack, std::less<>> assetPacks;

	std::optional<std::filesystem::path> FindMissingLevelSourceInput(const ProjectLevelCatalogEntry& level) const;
	std::optional<std::filesystem::path> FindMissingAssetPackInput(std::string_view assetPackId) const;
};

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot);
ProjectLevelCatalog ParseProjectLevelCatalog(const std::filesystem::path& projectRoot, std::string_view text);

inline constexpr std::size_t MaximumProjectLevelCatalogBytes = 1024 * 1024;
