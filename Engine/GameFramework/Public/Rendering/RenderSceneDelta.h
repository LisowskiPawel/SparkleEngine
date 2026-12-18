#pragma once

#include "GameFramework/Public/Rendering/RenderAssetHandles.h"
#include "GameFramework/Public/Rendering/RenderObjectId.h"
#include "GameFramework/Public/Rendering/RenderResourceTables.h"
#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"
#include "GameFramework/Public/Scene/Meshes/MeshInstanceGroup.h"
#include "GameFramework/Public/Scene/Meshes/SceneMeshKind.h"
#include "GameFramework/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <optional>
#include <vector>

struct RenderObjectStaticData final
{
	ImmutableRenderMeshHandle Mesh;
	MaterialHandle Material = MaterialHandle::Invalid();
	RenderSkeletonAssetHandle Skeleton;
	SceneMeshKind MeshKind = SceneMeshKind::Static;
	SceneMeshAssetIndex MeshAssetIndex = kInvalidSceneMeshAssetIndex;
	SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
};

struct RenderObjectCreate final
{
	RenderObjectId Object;
	RenderObjectStaticData Static;
};

struct RenderMaterialUpdate final
{
	RenderObjectId Object;
	MaterialHandle Material;
};

struct RenderSkyPublication final
{
	bool bPublished = false;
	std::optional<SceneSkyDesc> Value;
};

struct RenderSceneDelta final
{
	std::uint64_t SceneGeneration = 0;
	std::uint64_t SequenceNumber = 0;
	bool bResetScene = false;
	std::vector<RenderObjectCreate> Creates;
	std::vector<RenderMaterialUpdate> MaterialUpdates;
	// Immutable resource tables are structural publications. They are present on a
	// scene reset, not recopied through every dynamic scene update.
	std::optional<RenderMaterialTable> Materials;
	std::optional<RenderTextureTable> Textures;
	std::vector<SceneMeshInstanceGroupData> InstanceGroups;
	RenderSkyPublication Sky;
};
