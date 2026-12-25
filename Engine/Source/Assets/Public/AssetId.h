// The stable identity by which one asset references another.

#pragma once

#include <cstdint>

namespace Assets
{
	using AssetId = std::uint64_t;

	inline constexpr AssetId InvalidAssetId = 0;
}
