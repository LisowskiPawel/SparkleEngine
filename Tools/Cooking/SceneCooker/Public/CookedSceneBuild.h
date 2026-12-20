#pragma once

#include "CookedMaterialAssetBuild.h"
#include "Types/ImportedGeometry.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Cooked/CookedSkeletonAsset.h"

#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>

#include <cstdint>
#include <vector>

struct CookedSkeletonAssetBuild final
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	std::vector<Assets::CookedSkeletonJointRecord> joints;
	ozz::animation::Skeleton evaluation;
};

struct CookedAnimationAssetBuild final
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	Assets::CookedAssetId targetSkeletonAssetId = Assets::InvalidCookedAssetId;
	float durationSeconds = 0.0f;
	ozz::animation::Animation animation;
};

struct CookedSceneAssetOutputs final
{
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<CookedMaterialAssetBuild> materialAssets;
	std::vector<CookedSkeletonAssetBuild> skeletonAssets;
	std::vector<CookedAnimationAssetBuild> animationAssets;
};

struct CookedSceneBuild final
{
	std::uint64_t sourceInstanceId = 0;
	Assets::CookedSceneManifest manifest;
	CookedSceneAssetOutputs outputs;
};
