#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/Scene/Lighting/SceneLightKind.h"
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
		bool bActive = true;
	};

	struct Light final
	{
		SceneLightKind Kind = SceneLightKind::Unknown;
		DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
		float Illuminance = 1.0f;
		float LuminousIntensity = 1.0f;
		float Luminance = 1.0f;
		float Range = 0.0f;
		float InnerAngleRadians = 0.0f;
		float OuterAngleRadians = 0.0f;
		DirectX::XMFLOAT2 AreaSize{0.0f, 0.0f};
		DirectX::XMFLOAT3 DistanceAttenuationCoefficients{0.0f, 0.0f, 1.0f};
		DirectX::XMFLOAT3 Direction{0.0f, -1.0f, 0.0f};
		DirectX::XMFLOAT3 Tangent{1.0f, 0.0f, 0.0f};
		float Radius = 0.05f;
		float AngularSizeRadians = 0.009308f;
		bool bCastShadow = true;
	};
}
