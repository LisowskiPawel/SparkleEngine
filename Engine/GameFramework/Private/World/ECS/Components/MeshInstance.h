#pragma once

namespace ECS
{
	struct MeshInstance final
	{
		std::uint64_t SourceInstanceId = 0;
		std::uint32_t SourceNodeIndex = EntityId::InvalidSlot;
		std::uint32_t SourceRecord = 0;
		Assets::CookedAssetId SkeletonAssetId = Assets::InvalidCookedAssetId;
		std::uint32_t MeshResourceIndex = 0;
	};
}
