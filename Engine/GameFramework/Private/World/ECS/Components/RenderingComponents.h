#pragma once

#include "GameFramework/Public/Scene/Meshes/MeshInstanceGroup.h"
#include "GameFramework/Public/World/WorldReadView.h"

namespace ECS
{
	struct MeshSourceIdentity final
	{
		std::uint64_t SourceInstanceId = 0;
		std::uint32_t SourceNodeIndex = EntityId::InvalidSlot;
		std::uint32_t SourceRecord = 0;
	};

	struct MeshInstance final
	{
		MeshSourceIdentity Source;
		Assets::CookedAssetId SkeletonAssetId = Assets::InvalidCookedAssetId;
		std::uint32_t MeshResourceIndex = 0;
		SceneMeshAssetIndex MeshAssetIndex = kInvalidSceneMeshAssetIndex;
		SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	};
}
