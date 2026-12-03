#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"

#include <ozz/animation/runtime/animation.h>

#include <cstdint>

struct AnimationClipResource final
{
	Assets::CookedAssetId animationAssetId = Assets::InvalidCookedAssetId;
	Assets::CookedAssetId targetSkeletonAssetId = Assets::InvalidCookedAssetId;
	std::uint64_t sourceInstanceId = 0;
	float durationSeconds = 0.0f;
	ozz::animation::Animation animation;
};
