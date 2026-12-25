// One skeleton ready for animation evaluation and skinning.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/Scene/Animation/SkeletonJoint.h"

#include <ozz/animation/runtime/skeleton.h>

#include <vector>

struct SkeletonResource final
{
	Assets::AssetId assetId = Assets::InvalidAssetId;
	std::vector<Assets::SkeletonJoint> joints;
	ozz::animation::Skeleton evaluation;
};
