// Describes one scene asset: what it places in the world and which other assets that needs.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"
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
	Assets::AssetId meshAssetId = Assets::InvalidAssetId;
	SceneMeshKind meshAssetKind = SceneMeshKind::Static;
};

// The indices select entries of the owning scene's mesh, material and skeleton references.
struct SceneInstanceDesc
{
	std::uint64_t sourceInstanceId = 0;
	std::uint32_t meshAssetIndex = 0;
	std::uint32_t materialAssetIndex = 0;
	std::uint32_t skeletonRefIndex = kInvalidSceneSkeletonIndex;
	std::uint32_t sourceNodeIndex = kInvalidSceneSourceNodeIndex;
	DirectX::XMFLOAT4X4 worldTransform = MathUtils::IdentityFloat4x4();
};

struct SceneAnimationReference
{
	Assets::AssetId animationAssetId = Assets::InvalidAssetId;
	std::uint64_t sourceInstanceId = 0;
};

struct SceneDesc final
{
	std::vector<SceneMeshReference> meshAssetReferences;
	std::vector<Assets::AssetId> materialAssetReferences;
	std::vector<SceneInstanceDesc> instances;
	std::vector<CameraDesc> cameras;
	std::vector<SceneLightDesc> lights;
	std::vector<Assets::AssetId> skeletonRefs;
	std::vector<SceneAnimationReference> animationReferences;
};
