#include "World/GameWorldState.h"

namespace ECS
{
	EntityId GameWorldState::AddMesh(SceneMeshInstanceData instance)
	{
		const auto entity = m_registry.Create();
		instance.View.Entity = entity;
		m_registry.Meshes.Add(std::move(instance.View));
		m_meshBindings.push_back(instance.Binding);
		m_meshFrame.emplace_back();
		return entity;
	}

	void GameWorldState::WriteMeshMaterial(EntityId entity, MaterialHandle material)
	{
		m_registry.Meshes.Edit(entity)->Material = material;
	}

	void GameWorldState::ExtractMeshRange(std::uint32_t begin, std::uint32_t end, std::uint32_t sceneIdentity) noexcept
	{
		const auto meshes = m_registry.Meshes.GetComponents();
		for (auto index = begin; index < end; ++index)
		{
			const auto& mesh = meshes[index];
			auto& frame = m_meshFrame[index];
			if (frame.bTransformDirty)
			{
				const auto matrix = mesh.LocalTransform.GetWorldMatrix();
				const auto inverseTranspose = DirectX::XMMatrixTranspose(DirectX::XMMatrixInverse(nullptr, matrix));
				DirectX::XMStoreFloat4x4(&frame.Object.WorldMatrix, matrix);
				DirectX::XMStoreFloat3x4(&frame.Object.WorldInverseTranspose, inverseTranspose);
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
