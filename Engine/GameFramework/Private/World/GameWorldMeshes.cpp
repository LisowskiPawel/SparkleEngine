#include "PCH.h"
#include "World/GameWorldState.h"

#include <utility>

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/WorldTransformConversion.h"

namespace ECS
{
	EntityId GameWorldState::AddMesh(const SceneMeshInstanceData& instance)
	{
		const EntityId entity = m_registry.Create();
		if (!entity.IsValid())
		{
			return entity;
		}
		const bool bComponentsAdded = AddMeshComponents(entity, instance);
		const bool bMeshAdded = bComponentsAdded && AddMeshSkinning(entity, instance);

		if (!bMeshAdded)
		{
			m_registry.Destroy(entity);
			return EntityId::Invalid();
		}
		MarkTransformDirty(entity);
		RecordChange(entity);
		return entity;
	}

	bool GameWorldState::AddMeshComponents(EntityId entity, const SceneMeshInstanceData& instance)
	{
		const LocalTransform local = WorldTransformConversion::ToLocal(instance.LocalTransform);

		const MeshInstance mesh{
		    .MeshResourceIndex = instance.MeshResourceIndex,
		    .MeshAssetId = instance.MeshAssetId,
		    .SkeletonAssetId = instance.SkeletonAssetId,
		    .Material = instance.Material,
		    .Kind = instance.Kind,
		    .MeshAssetIndex = instance.MeshAssetIndex,
		    .InstanceGroupIndex = instance.InstanceGroupIndex};

		const bool bLocalAdded = m_registry.Add(entity, local);
		const bool bTransformsAdded = bLocalAdded && m_registry.Add(entity, WorldTransform{});
		const bool bMeshStored = bTransformsAdded && (m_registry.Add(entity, mesh));
		const bool bVisibilityAdded = bMeshStored && (m_registry.Add(entity, Visibility{.bVisible = instance.bVisible}));

		return bVisibilityAdded && m_registry.Add(entity, instance.Source);
	}

	bool GameWorldState::AddMeshSkinning(EntityId entity, const SceneMeshInstanceData& instance)
	{
		if (instance.Kind != SceneMeshKind::Skeletal)
		{
			return true;
		}
		return m_registry.Add(entity, SkinningState{.SkeletonAssetId = instance.SkeletonAssetId});
	}

	std::span<const EntityId> GameWorldState::GetMeshEntities() const noexcept
	{
		return m_registry.GetStorage<MeshInstance>().GetEntities();
	}

	bool GameWorldState::WriteMeshMaterial(EntityId entity, MaterialHandle material) noexcept
	{
		const MeshInstance* mesh = m_registry.Get<MeshInstance>(entity);
		if (mesh == nullptr)
		{
			return false;
		}
		MeshInstance updated = *mesh;
		updated.Material = material;
		const bool bWritten = m_registry.Replace(entity, updated);
		if (bWritten)
		{
			RecordChange(entity);
		}
		return bWritten;
	}

	void GameWorldState::SetMeshInstanceGroups(std::vector<SceneMeshInstanceGroupData> groups)
	{
		m_meshInstanceGroups = std::move(groups);
		RecordChange(EntityId::Invalid());
	}

}
