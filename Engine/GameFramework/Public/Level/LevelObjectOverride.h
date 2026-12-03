#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/Scene/Transform.h"

#include <cstdint>

struct LevelObjectOverride final
{
	std::uint64_t SourceInstance = 0;
	std::uint32_t SourceNode = 0;
	// Record order comes from the cooked manifest before runtime instance grouping.
	std::uint32_t SourceRecord = 0;
	Assets::CookedAssetId MeshAssetId = Assets::InvalidCookedAssetId;
	Transform LocalTransform;
	Assets::CookedAssetId Material = Assets::InvalidCookedAssetId;
	bool bVisible = true;
};
