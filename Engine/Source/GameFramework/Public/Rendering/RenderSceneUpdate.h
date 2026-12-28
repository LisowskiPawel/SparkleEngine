// Describes what changed in the world since the last frame, in the form the renderer consumes.

#pragma once

#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"
#include "GameFramework/Public/Rendering/ImmutableRenderMeshHandle.h"
#include "GameFramework/Public/Rendering/MaterialHandle.h"
#include "GameFramework/Public/Rendering/RenderObjectId.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>
#include <vector>

struct RenderMaterialTable final
{
	std::vector<MaterialDesc> Values;
	std::uint32_t Generation = 0;
};

struct RenderObjectStaticData final
{
	ImmutableRenderMeshHandle Mesh;
	MaterialHandle Material;
	Assets::AssetId SkeletonAssetId = Assets::InvalidAssetId;
	SceneMeshKind MeshKind = SceneMeshKind::Static;
};

struct RenderObjectCreate final
{
	RenderObjectId Object;
	RenderObjectStaticData Static;
};

struct RenderJointMatrixRange final
{
	RenderObjectId Object;
	std::uint32_t JointMatrixOffset = 0;
	std::uint32_t JointMatrixCount = 0;
};

// What changes only when a level is installed or retired, or when its sky is edited.
struct RenderSceneDelta final
{
	std::uint64_t SceneGeneration = 0;
	bool bResetScene = false;
	std::vector<RenderObjectCreate> Creates;

	// Present on a scene reset only: the materials and joint ranges of a level never change while it is installed.
	std::optional<RenderMaterialTable> Materials;
	std::vector<RenderJointMatrixRange> JointMatrixRanges;
	bool bSkyChanged = false;
	// Empty while the level has no sky of its own.
	std::optional<SceneSkyDesc> Sky;
};

struct RenderObjectDynamicData final
{
	RenderObjectId Object;
	DirectX::XMFLOAT4X4 ObjectToWorldMatrix{};
	bool bVisible = true;
};

struct RenderLightData final
{
	RenderObjectId Object;
	SceneLightDesc Description;
};

// What may change every frame.
struct RenderSceneDynamicData final
{
	std::vector<RenderObjectDynamicData> Objects;
	std::vector<RenderLightData> Lights;
	std::vector<DirectX::XMFLOAT4X4> JointMatrices;
};

struct RenderSceneUpdate final
{
	RenderSceneDelta Structural;
	RenderSceneDynamicData Dynamic;
};
