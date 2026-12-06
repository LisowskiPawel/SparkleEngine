#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"

#include <DirectXMath.h>

#include <cstdint>
#include <limits>
#include <type_traits>

namespace Assets
{
	inline constexpr std::uint32_t kCookedSkeletonAssetMagic = 0x4B535A4Fu; // OZSK
	inline constexpr std::uint32_t kInvalidCookedSkeletonJointIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kMaxAnimationEvaluationJoints = 1024;

	struct SPARKLE_ENGINE_API CookedSkeletonJointRecord
	{
		std::uint32_t sourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();
		std::uint32_t evaluationJointIndex = kInvalidCookedSkeletonJointIndex;
		DirectX::XMFLOAT4X4 inverseBindMatrix;
	};

	// Followed by jointCount skin bindings and an Ozz skeleton archive.
	struct SPARKLE_ENGINE_API CookedSkeletonAssetHeader
	{
		CookedAssetHeader fileHeader{kCookedSkeletonAssetMagic};
		std::uint32_t jointCount = 0;
	};
}

static_assert(std::is_trivially_copyable_v<Assets::CookedSkeletonJointRecord>, "CookedSkeletonJointRecord must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedSkeletonAssetHeader>, "CookedSkeletonAssetHeader must stay trivially copyable.");
