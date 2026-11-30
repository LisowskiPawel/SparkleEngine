#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

enum class AssetCookerPlanStep : std::uint8_t
{
	Shaders,
	Textures,
	SceneAssets
};

struct AssetCookerSceneEntry final
{
	std::string sourceId;
	std::filesystem::path sourcePath;
};

struct AssetCookerSceneProduct final
{
	std::filesystem::path sceneAsset;
	std::vector<std::size_t> sourceIndices;
};

struct AssetCookerProjectCookPlan final
{
	std::string projectName;
	std::filesystem::path projectRoot;
	std::filesystem::path shaderCompilerPath;
	std::filesystem::path textureCookerPath;
	std::filesystem::path temporaryRoot;
	std::vector<AssetCookerSceneEntry> sceneEntries;
	std::vector<AssetCookerSceneProduct> sceneProducts;
	std::vector<AssetCookerPlanStep> steps;
};
