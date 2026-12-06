#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

enum class AssetCookScope : std::uint8_t
{
	SceneAssets,
	Textures
};

struct AssetCookerRequest final
{
	AssetCookScope scope;
	std::filesystem::path workspaceRoot;
	std::string toolProfile;
};

struct AssetCookerResult final
{
	int exitCode = 0;
	std::string error;
};

AssetCookerResult CookShowcaseContent(const AssetCookerRequest& request);
