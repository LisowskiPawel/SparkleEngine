#include "Assets/Loading/SceneMeshDecoder.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/MeshAssetLoader.h"
#include "Level/Loading/SceneLoadPackage.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelObjectOverride.h"
#include "Assets/Public/Scene/Transform.h"
#include "Core/Public/Diagnostics/Error.h"

#include <DirectXMath.h>

#include <algorithm>
#include <memory>
#include <span>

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

	static void AssembleMeshInstances(const CookedSceneManifest& manifest, std::span<const LevelObjectOverride> overrides, SceneLoadPackage& payload)
	{
		const auto meshKind = [&manifest](const CookedSceneInstanceRecord& instance) { return manifest.meshAssetReferences[instance.meshAssetIndex].meshAssetKind; };
		std::size_t nextStatic = 0;
		auto nextSkeletal = static_cast<std::size_t>(std::ranges::count(manifest.instances, SceneMeshKind::Static, meshKind));
		payload.meshes.resize(manifest.instances.size());
		for (std::uint32_t record = 0; record < manifest.instances.size(); ++record)
		{
			const auto& instance = manifest.instances[record];
			const auto& reference = manifest.meshAssetReferences[instance.meshAssetIndex];
			const bool bSkeletal = reference.meshAssetKind == SceneMeshKind::Skeletal;
			const auto skeleton = bSkeletal ? manifest.skeletonRefs[instance.skeletonRefIndex] : InvalidCookedAssetId;
			const auto group = bSkeletal ? kInvalidSceneMeshInstanceGroupIndex : instance.groupIndex;
			auto& mesh = payload.meshes[bSkeletal ? nextSkeletal++ : nextStatic++];
			mesh.Binding = {
				.Source = {.SourceInstanceId = instance.sourceInstanceId, .SourceNodeIndex = instance.sourceNodeIndex, .SourceRecord = record},
				.SkeletonAssetId = skeleton,
				.MeshResourceIndex = instance.meshAssetIndex,
				.InstanceGroupIndex = group
			};
			mesh.View.MeshAssetId = reference.meshAssetId;
			mesh.View.Kind = reference.meshAssetKind;
			if (!overrides.empty() && overrides.front().SourceRecord == record)
			{
				const auto& object = overrides.front();
				mesh.View.Material = ResolveSceneObjectMaterial(manifest, object);
				mesh.View.LocalTransform = object.LocalTransform;
				mesh.View.bVisible = object.bVisible;
				overrides = overrides.subspan(1);
			}
			else
			{
				mesh.View.LocalTransform = Transform(DirectX::XMLoadFloat4x4(&instance.worldTransform));
				mesh.View.Material = instance.materialAssetIndex == kInvalidCookedMaterialAssetIndex ? MaterialHandle::Invalid() : MaterialHandle(instance.materialAssetIndex);
			}
		}
		if (!overrides.empty())
		{
			throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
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

	void AssembleSceneMeshes(const CookedSceneManifest& manifest, std::span<const LevelObjectOverride> overrides, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget)
	{
		AssembleMeshGroups(manifest, payload, budget);
		budget.ReserveArray<ECS::SceneMeshInstanceData>(manifest.instances.size());
		AssembleMeshInstances(manifest, overrides, payload);
	}
}
