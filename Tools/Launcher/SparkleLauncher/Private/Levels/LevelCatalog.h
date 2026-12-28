// Launcher recipes and their local installation state.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct AssetPack final
{
	std::filesystem::path ManifestPath;
	std::filesystem::path RootPath;
	std::filesystem::path RequiredRelativePath;
	std::string SourcePageUrl;
	std::uintmax_t DownloadBytes = 0;
	bool bLocal = false;
	bool bMissing = false;
};

struct LauncherLevel final
{
	std::string Id;
	std::string DisplayName;
	std::string Description;

	std::filesystem::path RecipeDirectory;
	std::filesystem::path SourcePath;
	std::filesystem::path AssetDirectory;
	std::filesystem::path SceneSourcePath;
	std::vector<AssetPack> AssetPacks;
};

LauncherLevel LoadLauncherLevel(const std::filesystem::path& workspace, const std::string& id);
std::vector<LauncherLevel> ListLauncherLevels(const std::filesystem::path& workspace);
