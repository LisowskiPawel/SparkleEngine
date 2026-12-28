// The levels and source asset packs a project offers to its tools.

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

	// A scene that joins two packs: the second pack, and the Python module that writes the joined file from both.
	std::string addOnPackId;
	std::string prepareModule;
	std::filesystem::path preparedPath;

	// An acquired pack contains this file.
	std::filesystem::path GetRequiredPath() const { return rootPath / requiredRelativePath; }
};

struct ProjectLevelCatalog final
{
	std::vector<ProjectLevelCatalogEntry> levels;
	std::map<std::string, ProjectAssetPack, std::less<>> assetPacks;

	const ProjectLevelCatalogEntry& GetLevel(std::string_view id) const;
	std::optional<std::filesystem::path> FindMissingSource(const ProjectLevelCatalogEntry& level) const;
	// The packs whose download would supply the missing source of the level.
	std::vector<const ProjectAssetPack*> FindPacksToAcquire(const ProjectLevelCatalogEntry& level) const;
	// The pack whose recipe would write the missing source of the level.
	const ProjectAssetPack* FindPackToPrepare(const ProjectLevelCatalogEntry& level) const;
};

ProjectLevelCatalog LoadProjectLevelCatalog(const std::filesystem::path& projectRoot);
void SelectProjectLevelForCooking(const std::filesystem::path& projectRoot, std::string_view levelId);
