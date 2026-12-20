#include "Assets/Loading/SceneMeshDecoder.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/MeshAssetLoader.h"
#include "Level/Loading/SceneLoadPackage.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Scene/Transform.h"

#include <DirectXMath.h>

#include <memory>
#include <span>
#include <vector>

namespace Assets
{
	void DecodeMeshResources(
		std::span<const CookedSceneMeshAssetRef> references,
		const Files::FileSetReadScope& files,
		CookedAssetAllocationBudget& budget,
		std::span<std::shared_ptr<const Mesh>> resources)
	{
		for (std::size_t index = 0; index < references.size(); ++index)
		{
			const auto& reference = references[index];
			const auto path = Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId);
			const auto mapped = files.Map(path);
			resources[index] = MeshAssetLoader::Decode(mapped.GetBytes(), reference.meshAssetId, reference.meshAssetKind, budget);
		}
	}

	static void AssembleMeshInstances(const CookedSceneManifest& manifest, std::span<const SceneMeshAssetIndex> assetIndices, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<ECS::SceneMeshInstanceData>(manifest.instances.size());
		payload.meshes.reserve(manifest.instances.size());
		// Keep the existing world/entity order: static instances, then skeletal instances.
		for (const auto kind : {SceneMeshKind::Static, SceneMeshKind::Skeletal})
		{
			for (std::uint32_t record = 0; record < manifest.instances.size(); ++record)
			{
				const auto& instance = manifest.instances[record];
				const auto& reference = manifest.meshAssetReferences[instance.meshAssetIndex];
				if (reference.meshAssetKind != kind)
				{
					continue;
				}

				const Transform transform(DirectX::XMLoadFloat4x4(&instance.worldTransform));
				const auto material = instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(instance.materialAssetIndex);
				const bool bSkeletal = kind == SceneMeshKind::Skeletal;
				const auto skeleton = bSkeletal ? manifest.skeletonRefs[instance.skeletonRefIndex] : InvalidCookedAssetId;
				const auto group = bSkeletal ? kInvalidSceneMeshInstanceGroupIndex : instance.groupIndex;
				payload.meshes.push_back(
					{
						.View = {.LocalTransform = transform, .Material = material, .MeshAssetId = reference.meshAssetId, .Kind = kind},
						.Binding = {
							.Source = {.SourceInstanceId = instance.sourceInstanceId, .SourceNodeIndex = instance.sourceNodeIndex, .SourceRecord = record},
							.SkeletonAssetId = skeleton,
							.MeshResourceIndex = instance.meshAssetIndex,
							.MeshAssetIndex = assetIndices[instance.meshAssetIndex],
							.InstanceGroupIndex = group
						}
					});
			}
		}
	}

	static void AssembleMeshGroups(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<SceneMeshInstanceGroupKind>(manifest.instanceGroups.size());
		payload.meshInstanceGroups.reserve(manifest.instanceGroups.size());
		for (const auto& group : manifest.instanceGroups)
		{
			payload.meshInstanceGroups.push_back(group.groupKind);
		}
	}

	void AssembleSceneMeshes(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<SceneMeshAssetIndex>(manifest.meshAssetReferences.size());
		std::vector<SceneMeshAssetIndex> assetIndices;
		assetIndices.reserve(manifest.meshAssetReferences.size());
		SceneMeshAssetIndex staticIndex = 0;
		SceneMeshAssetIndex skeletalIndex = 0;
		for (const auto& reference : manifest.meshAssetReferences)
		{
			assetIndices.push_back(reference.meshAssetKind == SceneMeshKind::Skeletal ? skeletalIndex++ : staticIndex++);
		}
		AssembleMeshGroups(manifest, payload, budget);
		AssembleMeshInstances(manifest, assetIndices, payload, budget);
	}
}
