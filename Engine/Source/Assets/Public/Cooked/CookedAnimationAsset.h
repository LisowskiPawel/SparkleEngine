#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"

#include <cstdint>
#include <type_traits>

namespace Assets
{
	inline constexpr std::uint32_t kCookedAnimationAssetMagic = 0x4E415A4Fu; // OZAN
	inline constexpr std::uint32_t kMaxCookedAnimationKeys = 4000000;

	// Followed by an Ozz animation archive. The authored duration can be zero.
	struct CookedAnimationAssetHeader
	{
		CookedAssetHeader fileHeader{kCookedAnimationAssetMagic};
		float durationSeconds = 0.0f;
		CookedAssetId targetSkeletonAssetId = InvalidCookedAssetId;
	};
}

static_assert(std::is_trivially_copyable_v<Assets::CookedAnimationAssetHeader>, "CookedAnimationAssetHeader must stay trivially copyable.");
