// Records what a level changes on one object of its scene asset.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/Scene/Transform.h"

#include <cstdint>

struct LevelObjectOverride final
{
	std::uint64_t SourceInstance = 0;
	std::uint32_t SourceNode = 0;
	// Record order comes from the scene asset before runtime instance grouping.
	std::uint32_t SourceRecord = 0;
	Assets::AssetId MeshAssetId = Assets::InvalidAssetId;

	Transform LocalTransform;
	Assets::AssetId Material = Assets::InvalidAssetId;
	bool bVisible = true;
};
