// Names the stable identity of one cooked asset.

#pragma once

#include <cstdint>

namespace Assets
{
	using AssetId = std::uint64_t;

	inline constexpr AssetId InvalidAssetId = 0;
}
