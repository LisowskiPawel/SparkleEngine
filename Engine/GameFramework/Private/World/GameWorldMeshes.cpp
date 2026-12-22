#include "World/GameWorldState.h"

#include <algorithm>

namespace ECS
{
	void GameWorldState::AddMesh(SceneMeshInstanceData&& instance, std::uint32_t sceneIdentity)
	{
		instance.View.Entity = CreateEntity();
		instance.View.Material = m_resources.BindMaterial(instance.View.Material, sceneIdentity);
		const auto meshResource = &Assets::CookedSceneMaterialVariantMappingRecord::meshAssetIndex;
		if (std::ranges::binary_search(m_variantMappings, instance.Binding.MeshResourceIndex, {}, meshResource))
		{
			const auto slot = static_cast<std::uint32_t>(m_meshBindings.size());
			m_variantMeshes.push_back({.Slot = slot, .BaseMaterial = instance.View.Material});
		}
		EditScene().Meshes.Add(std::move(instance.View));
		m_meshBindings.push_back(instance.Binding);
		m_meshFrame.emplace_back();
	}

	void GameWorldState::ExtractMeshRange(std::uint32_t begin, std::uint32_t end, std::uint32_t sceneIdentity) noexcept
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
				frame.Object.Object = RenderObjectId::FromParts(index, sceneIdentity);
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
