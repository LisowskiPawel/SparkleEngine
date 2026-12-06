#include "PCH.h"

#include "Assets/Loading/SceneMeshDecoder.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Assets/Loaders/MeshAssetLoader.h"
#include "Assets/SceneAssetPayload.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Scene/Transform.h"

#include <DirectXMath.h>

#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace Assets
{
	void DecodeMeshResources(std::span<const CookedSceneMeshAssetRef> references, CookedAssetFileSet& files, std::span<std::shared_ptr<const Mesh>> resources)
	{
		for (std::size_t index = 0; index < references.size(); ++index)
		{
			const auto& reference = references[index];
			const auto path = Paths::CookedMeshAsset(reference.meshAssetId);
			resources[index] = MeshAssetLoader::Decode(files.Get(path), reference.meshAssetId, reference.meshAssetKind, files.GetAllocationBudget());
			files.Release(path);
		}
	}

	static void AssembleMeshInstances(const CookedSceneManifest& manifest, std::span<const SceneMeshAssetIndex> assetIndices, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<ECS::SceneMeshInstanceData>(manifest.instances.size());
		payload.meshes.reserve(manifest.instances.size());
		// Keep the existing world/entity order: static instances, then skeletal instances.
		for (const auto kind : {CookedMeshAssetKind::Static, CookedMeshAssetKind::Skeletal})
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
				auto& mesh = payload.meshes.emplace_back();
				mesh.MeshResourceIndex = instance.meshAssetIndex;
				mesh.LocalTransform = transform;
				mesh.Material = material;
				mesh.MeshAssetId = reference.meshAssetId;
				mesh.MeshAssetIndex = assetIndices[instance.meshAssetIndex];
				mesh.Source = {.SourceInstanceId = instance.sourceInstanceId, .SourceNodeIndex = instance.sourceNodeIndex, .SourceRecord = record};
				if (kind == CookedMeshAssetKind::Skeletal)
				{
					mesh.Kind = SceneMeshKind::Skeletal;
					mesh.SkeletonAssetId = manifest.skeletonRefs[instance.skeletonRefIndex];
				}
				else
				{
					mesh.InstanceGroupIndex = instance.groupIndex;
				}
			}
		}
	}

	static SceneMeshInstanceGroupKind DecodeGroupKind(CookedSceneInstanceGroupKind kind) noexcept
	{
		switch (kind)
		{
			case CookedSceneInstanceGroupKind::SharedMeshReference:
				return SceneMeshInstanceGroupKind::SharedMeshReference;
			case CookedSceneInstanceGroupKind::AuthoredInstanceGroup:
				return SceneMeshInstanceGroupKind::AuthoredInstanceGroup;
			case CookedSceneInstanceGroupKind::None:
			default:
				return SceneMeshInstanceGroupKind::None;
		}
	}

	static void AssembleMeshGroups(const CookedSceneManifest& manifest, std::span<const SceneMeshAssetIndex> assetIndices, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		if (manifest.instanceGroups.empty())
		{
			return;
		}
		budget.ReserveArray<SceneMeshInstanceGroupData>(manifest.instanceGroups.size());
		payload.meshInstanceGroups.reserve(manifest.instanceGroups.size());
		for (const auto& group : manifest.instanceGroups)
		{
			const auto material = group.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(group.materialAssetIndex);
			payload.meshInstanceGroups.push_back(
			    {.meshAssetId = manifest.meshAssetReferences[group.meshAssetIndex].meshAssetId,
			        .meshAssetIndex = assetIndices[group.meshAssetIndex],
			        .materialHandle = material,
			        .groupKind = DecodeGroupKind(group.groupKind),
			        .flags = group.flags});
		}
	}

	void AssembleSceneMeshes(const CookedSceneManifest& manifest, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<SceneMeshAssetIndex>(manifest.meshAssetReferences.size());
		std::vector<SceneMeshAssetIndex> assetIndices;
		assetIndices.reserve(manifest.meshAssetReferences.size());
		SceneMeshAssetIndex staticIndex = 0;
		SceneMeshAssetIndex skeletalIndex = 0;
		for (const auto& reference : manifest.meshAssetReferences)
		{
			assetIndices.push_back(reference.meshAssetKind == CookedMeshAssetKind::Skeletal ? skeletalIndex++ : staticIndex++);
		}
		AssembleMeshInstances(manifest, assetIndices, payload, budget);
		AssembleMeshGroups(manifest, assetIndices, payload, budget);
	}
}
