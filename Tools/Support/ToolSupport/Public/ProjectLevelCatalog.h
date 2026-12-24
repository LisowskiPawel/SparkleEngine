#pragma once

#include "Assets/Public/Scene/Animation/RequiredSourceAnimation.h"

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

inline constexpr auto kProjectLevelCatalogFile = "Levels.json";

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
	std::optional<RequiredSourceAnimation> requiredAnimation;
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

	const ProjectLevelCatalogEntry& GetLevel(std::string_view id) const;
	std::optional<std::filesystem::path> FindMissingLevelSourceInput(const ProjectLevelCatalogEntry& level) const;
	std::optional<std::filesystem::path> FindMissingAssetPackInput(std::string_view assetPackId) const;
};

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot);
void SelectProjectLevelForCooking(const std::filesystem::path& projectRoot, std::string_view levelId);
