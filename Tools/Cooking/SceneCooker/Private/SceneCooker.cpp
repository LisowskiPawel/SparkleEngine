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
		const std::uint64_t id = Hash::Fnv1a64(std::format("{}#mesh#{}", sourceId, index));
		const bool bSkinned = !primitives[index].skinInfluences.empty();
		scene.meshAssetReferences.push_back({id, bSkinned ? SceneMeshKind::Skeletal : SceneMeshKind::Static});
	}
}

static void AppendMaterialReferences(std::size_t materialCount, std::string_view sourceId, SceneDesc& scene)
{
	for (std::size_t index = 0; index < materialCount; ++index)
	{
		const auto id = Hash::Fnv1a64(std::format("{}#material#{}", sourceId, index));
		scene.materialAssetReferences.push_back(id);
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
		const DirectX::XMMATRIX transform = DirectX::XMLoadFloat4x4(&instance.worldTransform);
		if (!DirectX::XMMatrixDecompose(&scale, &rotation, &translation, transform))
		{
			throw Diagnostics::Error(std::format("Scene node {} is sheared; bake its transform before export.", instance.sourceNodeIndex));
		}
	}
}

CookedSceneBuild BuildCookedScene(ImportedScene&& importedScene, std::string_view sourceId)
{
	CookedSceneBuild build;
	build.sourceInstanceId = Hash::Fnv1a64(sourceId);
	if (build.sourceInstanceId == 0)
	{
		throw Diagnostics::Error("Scene source hashes to the reserved null instance identity.");
	}

	RequirePlaceable(importedScene.meshInstances);
	AppendMeshReferences(importedScene.meshPrimitives, sourceId, build.scene);
	build.materials = MaterialCooker::BuildMaterials(importedScene.materials);
	AppendMaterialReferences(build.materials.size(), sourceId, build.scene);

	BuildCookedSkeletons(importedScene, sourceId, build);
	BuildCookedAnimations(importedScene, sourceId, build);
	for (auto& instance : importedScene.meshInstances)
	{
		instance.sourceInstanceId = build.sourceInstanceId;
	}
	build.scene.instances = std::move(importedScene.meshInstances);
	build.scene.cameras = std::move(importedScene.cameras);
	build.scene.lights = std::move(importedScene.lights);
	build.meshPrimitives = std::move(importedScene.meshPrimitives);
	return build;
}
