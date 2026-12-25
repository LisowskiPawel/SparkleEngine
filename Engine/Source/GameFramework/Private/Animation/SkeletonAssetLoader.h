// Loads a skeleton asset into its playable form, rejecting data the animation runtime could not safely accept.

#pragma once

#include "Animation/SkeletonResource.h"
#include "Assets/Public/AssetLoadBudget.h"

#include <cstdint>
#include <span>

SkeletonResource LoadSkeleton(std::span<const std::uint8_t> bytes, Assets::AssetId assetId, Assets::AssetLoadBudget& budget);
