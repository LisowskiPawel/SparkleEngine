#pragma once

#include "CookedMaterialAssetBuild.h"
#include "CookedMeshAssetBuild.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "GameFramework/Public/Assets/Cooked/CookedAnimationAsset.h"
#include "GameFramework/Public/Assets/Cooked/CookedSkeletonAsset.h"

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
	std::vector<CookedMeshAssetBuild> meshAssets;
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
