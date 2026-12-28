// Describes one scene asset: what it places in the world and which other assets that needs.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Core/Public/Math/MathUtils.h"

#include <DirectXMath.h>

#include <cstdint>
#include <limits>
#include <vector>

inline constexpr std::uint32_t kInvalidSceneMaterialIndex = (std::numeric_limits<std::uint32_t>::max)();
inline constexpr std::uint32_t kInvalidSceneSkeletonIndex = (std::numeric_limits<std::uint32_t>::max)();
inline constexpr std::uint32_t kInvalidSceneSourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();

struct SceneMeshReference
{
	Assets::AssetId MeshAssetId = Assets::InvalidAssetId;
	SceneMeshKind MeshAssetKind = SceneMeshKind::Static;
};

// The indices select entries of the owning scene's mesh, material and skeleton references.
struct SceneInstanceDesc
{
	std::uint64_t SourceInstanceId = 0;
	std::uint32_t MeshAssetIndex = 0;
	std::uint32_t MaterialAssetIndex = 0;
	std::uint32_t SkeletonRefIndex = kInvalidSceneSkeletonIndex;
	std::uint32_t SourceNodeIndex = kInvalidSceneSourceNodeIndex;
	DirectX::XMFLOAT4X4 WorldTransform = MathUtils::IdentityFloat4x4();
};

struct SceneAnimationReference
{
	Assets::AssetId AnimationAssetId = Assets::InvalidAssetId;
	std::uint64_t SourceInstanceId = 0;
};

struct SceneDesc final
{
	std::vector<SceneMeshReference> MeshAssetReferences;
	std::vector<Assets::AssetId> MaterialAssetReferences;
	std::vector<SceneInstanceDesc> Instances;

	std::vector<CameraDesc> Cameras;
	std::vector<SceneLightDesc> Lights;

	std::vector<Assets::AssetId> SkeletonRefs;
	std::vector<SceneAnimationReference> AnimationReferences;
};
