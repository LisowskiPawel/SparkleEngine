#include "World/GameWorldState.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/WorldTransformConversion.h"

namespace ECS
{
	void GameWorldState::WriteTransform(EntityId entity, const Transform& transform) noexcept
	{
		*m_registry.GetMutable<LocalTransform>(entity) = WorldTransformConversion::ToLocal(transform);
		MarkTransformDirty(entity);
		RecordChange(entity);
	}

	Transform GameWorldState::ReadTransform(EntityId entity) const noexcept
	{
		return WorldTransformConversion::ToPublic(*m_registry.Get<LocalTransform>(entity));
	}

	void GameWorldState::WriteVisibility(EntityId entity, bool bVisible) noexcept
	{
		m_registry.GetMutable<Visibility>(entity)->bVisible = bVisible;
		RecordChange(entity);
	}

	bool GameWorldState::ReadVisibility(EntityId entity) const noexcept
	{
		return m_registry.Get<Visibility>(entity)->bVisible;
	}
}
