// Launcher recipes and their local installation state.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct AssetPack final
{
	std::filesystem::path manifestPath;
	std::filesystem::path rootPath;
	std::filesystem::path requiredRelativePath;
	std::string sourcePageUrl;
	std::uintmax_t downloadBytes = 0;
	bool bLocal = false;
	bool bMissing = false;
};

struct LauncherLevel final
{
	std::string id;
	std::string displayName;
	std::string description;
	std::filesystem::path recipeDirectory;
	std::filesystem::path sourcePath;
	std::filesystem::path assetDirectory;
	std::filesystem::path sceneSourcePath;
	std::vector<AssetPack> assetPacks;
	bool bNeedsLocalFiles = false;
	bool bNeedsSync = false;
};

LauncherLevel LoadLauncherLevel(const std::filesystem::path& workspace, const std::string& id);
std::vector<LauncherLevel> ListLauncherLevels(const std::filesystem::path& workspace);
