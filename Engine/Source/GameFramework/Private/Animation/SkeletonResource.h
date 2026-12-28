// One skeleton ready for animation evaluation and skinning.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/Scene/Animation/SkeletonJoint.h"

#include <ozz/animation/runtime/skeleton.h>

#include <cstdint>
#include <span>
#include <vector>

struct SkeletonResource final
{
	Assets::AssetId AssetId = Assets::InvalidAssetId;
	std::vector<Assets::SkeletonJoint> Joints;
	ozz::animation::Skeleton Evaluation;
};

SkeletonResource LoadSkeleton(std::span<const std::uint8_t> bytes, Assets::AssetId assetId);
