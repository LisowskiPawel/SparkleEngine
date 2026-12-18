#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/Scene/Lighting/SceneLightDesc.h"
#include "GameFramework/Public/Scene/Camera/CameraDesc.h"
#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"
#include "GameFramework/Public/Scene/Meshes/MeshInstanceGroup.h"
#include "GameFramework/Public/Scene/Meshes/SceneMeshKind.h"

#include <DirectXMath.h>
#include <cstdint>

namespace ECS
{
	struct MeshInstance final
	{
		std::uint32_t MeshResourceIndex = 0;
		Assets::CookedAssetId MeshAssetId = Assets::InvalidCookedAssetId;
		Assets::CookedAssetId SkeletonAssetId = Assets::InvalidCookedAssetId;
		MaterialHandle Material = MaterialHandle::Invalid();
		SceneMeshKind Kind = SceneMeshKind::Static;
		SceneMeshAssetIndex MeshAssetIndex = kInvalidSceneMeshAssetIndex;
		SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	};

	struct Visibility final
	{
		bool bVisible = true;
	};

	struct Camera final
	{
		float FovYDegrees = 60.0f;
		float NearZ = 0.1f;
		float FarZ = 1000.0f;
		float AspectRatio = 1.0f;
		CameraProjectionKind ProjectionKind = CameraProjectionKind::Perspective;
	};

	struct Light final
	{
		DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
		SceneLightPayload Payload;
	};
}
