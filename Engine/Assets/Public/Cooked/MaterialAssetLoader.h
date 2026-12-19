#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <span>
#include <cstdint>

struct MaterialDesc;

namespace Assets
{
	class CookedAssetAllocationBudget;

	namespace MaterialAssetLoader
	{
		SPARKLE_ASSETS_API MaterialDesc Decode(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget);
	}
}
