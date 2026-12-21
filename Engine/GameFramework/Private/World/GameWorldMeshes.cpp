#include "World/GameWorldState.h"

namespace ECS
{
	void GameWorldState::AddMesh(SceneMeshInstanceData&& instance)
	{
		instance.View.Entity = CreateEntity();
		m_meshes.Add(std::move(instance.View));
		m_meshBindings.push_back(instance.Binding);
		m_meshFrame.emplace_back();
	}

	void GameWorldState::ExtractMeshRange(std::uint32_t begin, std::uint32_t end, std::uint32_t sceneIdentity) noexcept
	{
		const auto meshes = m_meshes.GetComponents();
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
