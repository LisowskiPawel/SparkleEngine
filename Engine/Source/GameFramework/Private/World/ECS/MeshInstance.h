// Binds one world mesh to the scene instance, skeleton and mesh resource it came from.

#pragma once

#include "Assets/Public/AssetId.h"
#include "GameFramework/Public/World/EntityId.h"

#include <cstdint>

namespace ECS
{
	struct MeshInstance final
	{
		std::uint64_t SourceInstanceId = 0;
		std::uint32_t SourceNodeIndex = EntityId::InvalidSlot;
		std::uint32_t SourceRecord = 0;
		Assets::AssetId SkeletonAssetId = Assets::InvalidAssetId;
		std::uint32_t MeshResourceIndex = 0;
	};
}
