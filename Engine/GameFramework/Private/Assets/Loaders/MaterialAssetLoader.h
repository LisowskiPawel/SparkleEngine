#pragma once

#include <span>
#include <cstdint>

struct MaterialDesc;

namespace Assets
{
	class CookedAssetAllocationBudget;

	namespace MaterialAssetLoader
	{
		MaterialDesc Decode(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget);
	}
}
