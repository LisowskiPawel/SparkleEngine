#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"
#include "GameFramework/Public/Scene/Meshes/MeshInstanceGroup.h"
#include "GameFramework/Public/Scene/Meshes/SceneMeshKind.h"
#include "GameFramework/Public/Scene/Transform.h"
#include "World/ECS/Components/EditorComponents.h"

#include <cstdint>

namespace ECS
{
	struct SceneMeshInstanceData final
	{
		std::uint32_t MeshResourceIndex = 0;
		Transform LocalTransform;
		MaterialHandle Material = MaterialHandle::Invalid();
		Assets::CookedAssetId MeshAssetId = Assets::InvalidCookedAssetId;
		Assets::CookedAssetId SkeletonAssetId = Assets::InvalidCookedAssetId;
		MeshSourceIdentity Source;
		SceneMeshAssetIndex MeshAssetIndex = kInvalidSceneMeshAssetIndex;
		SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
		SceneMeshKind Kind = SceneMeshKind::Static;
		bool bVisible = true;
	};
}
