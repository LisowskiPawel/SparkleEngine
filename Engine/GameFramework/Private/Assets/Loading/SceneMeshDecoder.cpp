#include "PCH.h"

#include "Assets/Loading/SceneMeshDecoder.h"
#include "Assets/Cooked/LoadedSceneManifest.h"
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

	static std::vector<float> CopyMorphWeights(const LoadedSceneManifest& manifest, const CookedSceneInstanceRecord& instance)
	{
		if (instance.firstMorphWeight == kInvalidCookedSceneMorphWeightIndex || instance.morphWeightCount == 0)
		{
			return {};
		}
		const auto weights = std::span(manifest.morphWeights).subspan(instance.firstMorphWeight, instance.morphWeightCount);
		return {weights.begin(), weights.end()};
	}

	static void AssembleMeshInstances(
	    const LoadedSceneManifest& manifest,
	    std::span<const std::shared_ptr<const Mesh>> meshes,
	    std::span<const SceneMeshAssetIndex> assetIndices,
	    SceneAssetPayload& payload,
	    CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<ECS::SceneMeshInstanceData>(manifest.instances.size());
		payload.meshes.reserve(manifest.instances.size());
		// Keep the existing world/entity order: static instances, then skeletal instances.
		for (const auto kind : {CookedMeshAssetKind::Static, CookedMeshAssetKind::Skeletal})
		{
			for (const auto& instance : manifest.instances)
			{
				const auto& reference = manifest.meshAssetReferences[instance.meshAssetIndex];
				if (reference.meshAssetKind != kind)
				{
					continue;
				}

				const Transform transform(DirectX::XMLoadFloat4x4(&instance.worldTransform));
				const auto material = instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(instance.materialAssetIndex);
				auto& mesh = payload.meshes.emplace_back();
				mesh.Resource = meshes[instance.meshAssetIndex];
				mesh.LocalTransform = transform;
				mesh.Material = material;
				mesh.MeshAssetId = reference.meshAssetId;
				mesh.MeshAssetIndex = assetIndices[instance.meshAssetIndex];
				mesh.SourceNodeIndex = instance.sourceNodeIndex;
				mesh.SourceInstanceId = instance.sourceInstanceId;
				if (kind == CookedMeshAssetKind::Skeletal)
				{
					mesh.Kind = SceneMeshKind::Skeletal;
					mesh.SkeletonAssetId = manifest.skeletonRefs[instance.skeletonRefIndex].skeletonAssetId;
					budget.ReserveArray<float>(instance.morphWeightCount);
					mesh.InitialMorphWeights = CopyMorphWeights(manifest, instance);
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

	static void AssembleMeshGroups(const LoadedSceneManifest& manifest, std::span<const SceneMeshAssetIndex> assetIndices, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		if (manifest.instanceGroups.empty())
		{
			return;
		}
		budget.ReserveArray<SceneMeshInstanceGroupData>(manifest.instanceGroups.size());
		payload.meshInstanceGroups.reserve(manifest.instanceGroups.size());
		std::size_t staticInstanceCount = 0;
		std::size_t scanned = 0;
		// Group records point at the manifest order. World instances put static meshes first.
		budget.ReserveArray<std::uint32_t>(manifest.instances.size());
		std::vector<std::uint32_t> staticIndices(manifest.instances.size());
		for (const auto& instance : manifest.instances)
		{
			staticIndices[scanned++] = static_cast<std::uint32_t>(staticInstanceCount);
			staticInstanceCount += manifest.meshAssetReferences[instance.meshAssetIndex].meshAssetKind == CookedMeshAssetKind::Static;
		}
		for (const auto& group : manifest.instanceGroups)
		{
			const auto material = group.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(group.materialAssetIndex);
			payload.meshInstanceGroups.push_back(
			    {.meshAssetId = manifest.meshAssetReferences[group.meshAssetIndex].meshAssetId,
			        .meshAssetIndex = assetIndices[group.meshAssetIndex],
			        .materialHandle = material,
			        .firstInstance = staticIndices[group.firstInstance],
			        .instanceCount = group.instanceCount,
			        .groupKind = DecodeGroupKind(group.groupKind),
			        .flags = group.flags});
		}
	}

	static void AssembleMaterialVariants(const LoadedSceneManifest& manifest, std::span<const SceneMeshAssetIndex> assetIndices, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<MaterialVariantDesc>(manifest.materialVariants.size());
		budget.ReserveArray<SceneAssetMaterialVariantMapping>(manifest.materialVariantMappings.size());
		payload.materialVariants.reserve(manifest.materialVariants.size());
		for (const auto& variant : manifest.materialVariants)
		{
			payload.materialVariants.push_back({variant.name, variant.sourceVariantIndex});
		}

		payload.materialVariantMappings.reserve(manifest.materialVariantMappings.size());
		for (const auto& mapping : manifest.materialVariantMappings)
		{
			const auto kind = manifest.meshAssetReferences[mapping.meshAssetIndex].meshAssetKind;
			payload.materialVariantMappings.push_back(
			    {.meshAssetIndex = assetIndices[mapping.meshAssetIndex],
			        .meshKind = kind == CookedMeshAssetKind::Skeletal ? SceneMeshKind::Skeletal : SceneMeshKind::Static,
			        .variantIndex = mapping.variantIndex,
			        .material = MaterialHandle(mapping.materialAssetIndex)});
		}
	}

	void AssembleSceneMeshes(const LoadedSceneManifest& manifest, std::span<const std::shared_ptr<const Mesh>> meshes, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget)
	{
		budget.ReserveArray<SceneMeshAssetIndex>(meshes.size());
		std::vector<SceneMeshAssetIndex> assetIndices;
		assetIndices.reserve(meshes.size());
		SceneMeshAssetIndex staticIndex = 0;
		SceneMeshAssetIndex skeletalIndex = 0;
		for (const auto& reference : manifest.meshAssetReferences)
		{
			assetIndices.push_back(reference.meshAssetKind == CookedMeshAssetKind::Skeletal ? skeletalIndex++ : staticIndex++);
		}
		AssembleMeshInstances(manifest, meshes, assetIndices, payload, budget);
		AssembleMeshGroups(manifest, assetIndices, payload, budget);
		AssembleMaterialVariants(manifest, assetIndices, payload, budget);
	}
}
