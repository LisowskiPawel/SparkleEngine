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
		const LocalTransform local = WorldTransformConversion::ToLocal(instance.LocalTransform);

		const MeshInstance mesh{
		    .MeshResourceIndex = instance.MeshResourceIndex,
		    .MeshAssetId = instance.MeshAssetId,
		    .SkeletonAssetId = instance.SkeletonAssetId,
		    .Material = instance.Material,
		    .Kind = instance.Kind,
		    .MeshAssetIndex = instance.MeshAssetIndex,
		    .InstanceGroupIndex = instance.InstanceGroupIndex};

		m_registry.Add(entity, local);
		m_registry.Add(entity, WorldTransform{});
		m_registry.Add(entity, mesh);
		m_registry.Add(entity, Visibility{.bVisible = instance.bVisible});
		m_registry.Add(entity, instance.Source);
		if (instance.Kind == SceneMeshKind::Skeletal)
		{
			m_registry.Add(entity, SkinningState{});
		}
		return entity;
	}

	std::span<const EntityId> GameWorldState::GetMeshEntities() const noexcept
	{
		return m_registry.GetStorage<MeshInstance>().GetEntities();
	}

	void GameWorldState::WriteMeshMaterial(EntityId entity, MaterialHandle material) noexcept
	{
		m_registry.GetMutable<MeshInstance>(entity)->Material = material;
		RecordChange(entity);
	}

	void GameWorldState::SetMeshInstanceGroups(std::vector<SceneMeshInstanceGroupData> groups)
	{
		m_meshInstanceGroups = std::move(groups);
	}
}
