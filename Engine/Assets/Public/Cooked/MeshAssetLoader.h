#pragma once

#include "Assets/Public/AssetsAPI.h"

#include "Assets/Public/Cooked/CookedMeshAsset.h"

#include <span>
#include <memory>

struct Mesh;

namespace Assets
{
	class CookedAssetAllocationBudget;

	namespace MeshAssetLoader
	{
		SPARKLE_ASSETS_API std::shared_ptr<const Mesh> Decode(std::span<const std::uint8_t> bytes, CookedAssetId assetId, CookedMeshAssetKind expectedKind, CookedAssetAllocationBudget& budget);
	}
}
