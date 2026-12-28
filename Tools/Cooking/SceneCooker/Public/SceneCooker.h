// Turns one imported scene into the cooked files of that scene.

#pragma once

#include "Assets/Public/Scene/Animation/SkeletonJoint.h"
#include "SourceImporters/Public/ImportedScene.h"
#include "CookExecution/Public/StagedFileSet.h"

#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>

#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

struct CookedSkeletonAssetBuild final
{
	Assets::AssetId AssetId = Assets::InvalidAssetId;
	std::vector<Assets::SkeletonJoint> Joints;
	ozz::animation::Skeleton Evaluation;
};

struct CookedAnimationAssetBuild final
{
	Assets::AssetId AssetId = Assets::InvalidAssetId;
	Assets::AssetId TargetSkeletonAssetId = Assets::InvalidAssetId;
	float DurationSeconds = 0.0f;
	ozz::animation::Animation Animation;
};

// Mesh primitives and materials are in the order of the scene's mesh and material references.
struct CookedSceneBuild final
{
	std::uint64_t SourceInstanceId = 0;
	SceneDesc Scene;
	std::vector<ImportedMeshPrimitive> MeshPrimitives;
	std::vector<MaterialDesc> Materials;
	std::vector<CookedSkeletonAssetBuild> SkeletonAssets;
	std::vector<CookedAnimationAssetBuild> AnimationAssets;
};

CookedSceneBuild BuildCookedScene(ImportedScene&& importedScene, std::string_view sourceId);

// Readers see the staged files only after the caller commits the set.
void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, SparkleTools::StagedFileSet& files);
