#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedSkeletonAsset.h"

#include <ozz/animation/runtime/skeleton.h>

#include <vector>

struct SkeletonResource final
{
	Assets::CookedAssetId assetId = Assets::InvalidCookedAssetId;
	std::vector<Assets::CookedSkeletonJointRecord> joints;
	ozz::animation::Skeleton evaluation;
};
