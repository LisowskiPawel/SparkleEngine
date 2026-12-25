// Loads one cooked animation clip after admitting every size and key link of its Ozz archive.

#pragma once

#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/AssetLoadBudget.h"

#include <cstdint>
#include <span>

AnimationClipResource LoadAnimationClip(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons, Assets::AssetLoadBudget& budget);
