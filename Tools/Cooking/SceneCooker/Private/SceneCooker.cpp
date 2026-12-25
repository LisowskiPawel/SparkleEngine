// Builds the cooked form of one imported scene.

#include "SceneCooker/Public/SceneCooker.h"
#include "SceneCooker/Public/CookedSceneBuild.h"
#include "Animation/CookedAnimationAssetBuilder.h"
#include "MaterialCooker/Public/MaterialCooker.h"
#include "Skeletons/CookedSceneSkeletonBuilder.h"
#include "SourceImporters/Public/Types/ImportedScene.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/FnvHash.h"

#include <format>
#include <utility>

static void AppendMeshReferences(std::span<const ImportedMeshPrimitive> primitives, std::string_view sourceId, SceneDesc& scene)
{
	for (std::size_t index = 0; index < primitives.size(); ++index)
	{
		const auto id = Hash::Fnv1a64(std::format("{}#mesh#{}", sourceId, index));
		const auto kind = primitives[index].geometry.HasSkinInfluences() ? SceneMeshKind::Skeletal : SceneMeshKind::Static;
		scene.meshAssetReferences.push_back({id, kind});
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

CookedSceneBuild BuildCookedScene(ImportedScene&& importedScene, std::string_view sourceId)
{
	CookedSceneBuild build;
	build.sourceInstanceId = Hash::Fnv1a64(sourceId);
	if (build.sourceInstanceId == 0)
	{
		throw Diagnostics::Error("Scene source hashes to the reserved null instance identity.");
	}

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
