// Loads an animation asset into its playable form, rejecting data the animation runtime could not safely accept.

#pragma once

#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/AssetLoadBudget.h"

#include <cstdint>
#include <span>

AnimationClipResource LoadAnimationClip(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons, Assets::AssetLoadBudget& budget);
