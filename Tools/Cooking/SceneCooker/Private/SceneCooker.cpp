// Turns one imported scene into the cooked files of that scene.

#include "SceneCooker/Public/SceneCooker.h"

#include "SceneCookStages.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/FnvHash.h"
#include "MaterialCooker/Public/MaterialCooker.h"

#include <format>
#include <utility>

static void AppendMeshReferences(std::span<const ImportedMeshPrimitive> primitives, std::string_view sourceId, SceneDesc& scene)
{
	for (std::size_t index = 0; index < primitives.size(); ++index)
	{
		const auto meshIdentity = std::format("{}#mesh#{}", sourceId, index);
		const std::uint64_t id = Hash::Fnv1a64(meshIdentity);
		const bool bSkinned = !primitives[index].SkinInfluences.empty();
		scene.MeshAssetReferences.push_back({id, bSkinned ? SceneMeshKind::Skeletal : SceneMeshKind::Static});
	}
}

static void AppendMaterialReferences(std::size_t materialCount, std::string_view sourceId, SceneDesc& scene)
{
	for (std::size_t index = 0; index < materialCount; ++index)
	{
		const auto materialIdentity = std::format("{}#material#{}", sourceId, index);
		const auto id = Hash::Fnv1a64(materialIdentity);
		scene.MaterialAssetReferences.push_back(id);
	}
}

// The engine places an instance by translation, rotation and scale, so a sheared one could not appear where its scene puts it.
static void RequirePlaceable(std::span<const SceneInstanceDesc> instances)
{
	for (const SceneInstanceDesc& instance : instances)
	{
		DirectX::XMVECTOR scale;
		DirectX::XMVECTOR rotation;
		DirectX::XMVECTOR translation;
		const DirectX::XMMATRIX transform = DirectX::XMLoadFloat4x4(&instance.WorldTransform);
		const bool bXMMatrixDecompose = DirectX::XMMatrixDecompose(&scale, &rotation, &translation, transform);
		if (!bXMMatrixDecompose)
		{
			const std::string message = std::format("Scene node {} is sheared; bake its transform before export.", instance.SourceNodeIndex);
			throw Diagnostics::Error(message);
		}
	}
}

CookedSceneBuild BuildCookedScene(ImportedScene&& importedScene, std::string_view sourceId)
{
	CookedSceneBuild build;
	build.SourceInstanceId = Hash::Fnv1a64(sourceId);
	const bool bMissingSourceInstanceId = build.SourceInstanceId == 0;
	if (bMissingSourceInstanceId)
	{
		throw Diagnostics::Error("Scene source hashes to the reserved null instance identity.");
	}

	RequirePlaceable(importedScene.MeshInstances);
	AppendMeshReferences(importedScene.MeshPrimitives, sourceId, build.Scene);

	build.Materials = MaterialCooker::BuildMaterials(importedScene.Materials);
	const auto materialCount = build.Materials.size();
	AppendMaterialReferences(materialCount, sourceId, build.Scene);

	BuildCookedSkeletons(importedScene, sourceId, build);
	BuildCookedAnimations(importedScene, sourceId, build);

	for (auto& instance : importedScene.MeshInstances)
	{
		instance.SourceInstanceId = build.SourceInstanceId;
	}

	build.Scene.Instances = std::move(importedScene.MeshInstances);
	build.Scene.Cameras = std::move(importedScene.Cameras);
	build.Scene.Lights = std::move(importedScene.Lights);
	build.MeshPrimitives = std::move(importedScene.MeshPrimitives);

	return build;
}
