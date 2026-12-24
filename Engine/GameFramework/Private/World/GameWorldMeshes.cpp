#include "World/GameWorldState.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Level/Loading/SceneObjectOverrides.h"

#include <algorithm>
#include <utility>

namespace ECS
{
	void GameWorldState::AddMeshes(const LevelDesc& level, const Assets::CookedSceneManifest& manifest, std::stop_token stop)
	{
		if (!level.objects.empty() && level.objects.back().SourceRecord >= manifest.instances.size())
		{
			throw Diagnostics::Error("Saved scene object record is outside the cooked scene.");
		}
		const auto fallback = static_cast<std::uint32_t>(manifest.materialAssetReferences.size());
		const auto meshResource = &Assets::CookedSceneMaterialVariantMappingRecord::meshAssetIndex;
		for (const auto kind : {SceneMeshKind::Static, SceneMeshKind::Skeletal})
		{
			auto overrides = std::span(level.objects);
			const bool bSkeletal = kind == SceneMeshKind::Skeletal;
			for (std::uint32_t record = 0; record < manifest.instances.size(); ++record)
			{
				if (stop.stop_requested())
				{
					throw Diagnostics::Error("Scene load cancelled during world construction.");
				}
				const auto& instance = manifest.instances[record];
				const auto& resource = manifest.meshAssetReferences[instance.meshAssetIndex];
				const bool bHasOverride = !overrides.empty() && overrides.front().SourceRecord == record;
				const auto* saved = bHasOverride ? &overrides.front() : nullptr;
				overrides = overrides.subspan(bHasOverride ? 1 : 0);
				if (resource.meshAssetKind != kind)
				{
					continue;
				}

				WorldMeshReadData mesh{
				    .Entity = CreateEntity(),
				    .LocalTransform = saved ? saved->LocalTransform : Transform(DirectX::XMLoadFloat4x4(&instance.worldTransform)),
				    .Material = saved ? Assets::ResolveSceneObjectMaterial(manifest, *saved) : MaterialHandle(instance.materialAssetIndex),
				    .MeshAssetId = resource.meshAssetId,
				    .Kind = kind,
				    .bVisible = saved ? saved->bVisible : true};
				const MeshInstance binding{
				    .SourceInstanceId = instance.sourceInstanceId,
				    .SourceNodeIndex = instance.sourceNodeIndex,
				    .SourceRecord = record,
				    .SkeletonAssetId = bSkeletal ? manifest.skeletonRefs[instance.skeletonRefIndex] : Assets::InvalidCookedAssetId,
				    .MeshResourceIndex = instance.meshAssetIndex,
				    .InstanceGroupIndex = bSkeletal ? kInvalidSceneMeshInstanceGroupIndex : instance.groupIndex};
				const bool bHasVariants = std::ranges::binary_search(manifest.materialVariantMappings, instance.meshAssetIndex, {}, meshResource);
				AddMesh(std::move(mesh), binding, fallback, bHasVariants);
			}
		}
	}

	void GameWorldState::AddMesh(WorldMeshReadData mesh, MeshInstance binding, std::uint32_t fallback, bool bHasVariants)
	{
		const auto material = mesh.Material.IsValid() ? mesh.Material.GetIndex() : fallback;
		if (material == m_materials.Values.size())
		{
			m_materials.Values.emplace_back();
		}
		const auto sceneIdentity = m_materials.Generation;
		mesh.Material = MaterialHandle(material, sceneIdentity);
		const auto slot = static_cast<std::uint32_t>(m_meshBindings.size());
		if (bHasVariants)
		{
			m_variantMeshes.push_back({.Slot = slot, .BaseMaterial = mesh.Material});
		}
		m_scene->Meshes.Add(std::move(mesh));
		m_meshBindings.push_back(binding);
		m_meshFrame.push_back({.Object = {.Object = RenderObjectId::FromParts(slot, sceneIdentity)}});
	}

	void GameWorldState::ExtractMeshRange(std::uint32_t begin, std::uint32_t end) noexcept
	{
		const auto meshes = m_scene->Meshes.GetComponents();
		for (auto index = begin; index < end; ++index)
		{
			const auto& mesh = meshes[index];
			auto& frame = m_meshFrame[index];
			if (frame.bTransformDirty)
			{
				const auto matrix = mesh.LocalTransform.GetWorldMatrix();
				DirectX::XMStoreFloat4x4(&frame.Object.WorldMatrix, matrix);
				frame.bTransformDirty = false;
				frame.bPendingUpdate = true;
			}
			if (frame.Object.bVisible != mesh.bVisible)
			{
				frame.Object.bVisible = mesh.bVisible;
				frame.bPendingUpdate = true;
			}
		}
	}
}
