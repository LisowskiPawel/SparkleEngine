#pragma once

#include <span>
#include <cstdint>

namespace Assets
{
	class CookedAssetAllocationBudget;
	struct CookedSceneManifest;

	namespace SceneManifestLoader
	{
		CookedSceneManifest Decode(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget);
	}
}
