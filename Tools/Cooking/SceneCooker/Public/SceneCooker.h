// Turns one imported scene into the cooked files of that scene.

#pragma once

#include "Assets/Public/Scene/Animation/SkeletonJoint.h"
#include "SourceImporters/Public/ImportedScene.h"
#include "ToolSupport/Public/StagedFileSet.h"

#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>

#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

struct CookedSkeletonAssetBuild final
{
	Assets::AssetId assetId = Assets::InvalidAssetId;
	std::vector<Assets::SkeletonJoint> joints;
	ozz::animation::Skeleton evaluation;
};

struct CookedAnimationAssetBuild final
{
	Assets::AssetId assetId = Assets::InvalidAssetId;
	Assets::AssetId targetSkeletonAssetId = Assets::InvalidAssetId;
	float durationSeconds = 0.0f;
	ozz::animation::Animation animation;
};

// Mesh primitives and materials are in the order of the scene's mesh and material references.
struct CookedSceneBuild final
{
	std::uint64_t sourceInstanceId = 0;
	SceneDesc scene;
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<MaterialDesc> materials;
	std::vector<CookedSkeletonAssetBuild> skeletonAssets;
	std::vector<CookedAnimationAssetBuild> animationAssets;
};

CookedSceneBuild BuildCookedScene(ImportedScene&& importedScene, std::string_view sourceId);
// Readers see the staged files only after the caller commits the set.
void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, SparkleTools::StagedFileSet& files);
