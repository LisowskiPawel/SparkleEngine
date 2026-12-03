#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"

#include <compare>
#include <cstdint>
#include <limits>

namespace ECS
{
	struct AnimationResourceHandle final
	{
		std::uint32_t Slot = (std::numeric_limits<std::uint32_t>::max)();

		constexpr bool IsValid() const noexcept { return Slot != (std::numeric_limits<std::uint32_t>::max)(); }

		constexpr auto operator<=>(const AnimationResourceHandle&) const noexcept = default;
	};

	struct PoseSlotHandle final
	{
		std::uint32_t Slot = (std::numeric_limits<std::uint32_t>::max)();

		constexpr bool IsValid() const noexcept { return Slot != (std::numeric_limits<std::uint32_t>::max)(); }

		constexpr auto operator<=>(const PoseSlotHandle&) const noexcept = default;
	};

	struct AnimationState final
	{
		AnimationResourceHandle Resource;
		Assets::CookedAssetId AnimationAssetId = Assets::InvalidCookedAssetId;
		float TimeSeconds = 0.0f;
		float PlaybackRate = 1.0f;
		bool bPlaying = true;
		bool bLooping = true;
	};

	struct SkinningState final
	{
		PoseSlotHandle Pose;
		Assets::CookedAssetId SkeletonAssetId = Assets::InvalidCookedAssetId;
	};
}
