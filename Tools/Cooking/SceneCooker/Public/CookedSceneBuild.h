// Holds one scene ready to be written: its description and the assets the description references.

#pragma once

#include "Assets/Public/Scene/Animation/SkeletonJoint.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "SourceImporters/Public/Types/ImportedGeometry.h"

#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>

#include <cstdint>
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
