#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"

#include "Assets/Public/Scene/Materials/MaterialProperties.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace Assets
{
	inline constexpr std::uint32_t kCookedMaterialAssetMagic = 0x4C54414Du; // MATL

	struct CookedMaterialAssetHeader
	{
		CookedAssetHeader fileHeader{kCookedMaterialAssetMagic};
		std::uint32_t textureReferenceCount = 0;
		MaterialProperties properties;
	};
}

static_assert(std::is_trivially_copyable_v<Assets::CookedMaterialAssetHeader>, "CookedMaterialAssetHeader must stay trivially copyable.");

static_assert(offsetof(Assets::CookedMaterialAssetHeader, properties) == 8);
static_assert(sizeof(Assets::CookedMaterialAssetHeader) == 76);
