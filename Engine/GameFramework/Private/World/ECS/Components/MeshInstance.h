#pragma once

#include "GameFramework/Public/Scene/Meshes/MeshInstanceGroup.h"
#include "GameFramework/Public/World/WorldReadView.h"

namespace ECS
{
	struct MeshInstance final
	{
		std::uint64_t SourceInstanceId = 0;
		std::uint32_t SourceNodeIndex = EntityId::InvalidSlot;
		std::uint32_t SourceRecord = 0;
		Assets::CookedAssetId SkeletonAssetId = Assets::InvalidCookedAssetId;
		std::uint32_t MeshResourceIndex = 0;
		SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	};
}
