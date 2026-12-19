#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"

#include <cstdint>
#include <type_traits>

namespace Assets
{
	using CookedSceneSkeletonRef = CookedAssetId;

	struct CookedAnimationReference
	{
		CookedAssetId animationAssetId = InvalidCookedAssetId;
		std::uint64_t sourceInstanceId = 0;
	};

	inline constexpr std::size_t kCookedSceneMaterialVariantNameCapacity = 64;

	struct CookedSceneMaterialVariantRecord
	{
		char name[kCookedSceneMaterialVariantNameCapacity] = {};
	};

	struct CookedSceneMaterialVariantMappingRecord
	{
		std::uint32_t meshAssetIndex = 0;
		std::uint32_t variantIndex = 0;
		std::uint32_t materialAssetIndex = 0;
	};
}

static_assert(std::is_trivially_copyable_v<Assets::CookedSceneSkeletonRef>, "CookedSceneSkeletonRef must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedAnimationReference>, "CookedAnimationReference must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedSceneMaterialVariantRecord>, "CookedSceneMaterialVariantRecord must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedSceneMaterialVariantMappingRecord>, "CookedSceneMaterialVariantMappingRecord must stay trivially copyable.");
