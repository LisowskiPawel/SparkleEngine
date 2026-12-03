#include "PCH.h"
#include "World/GameWorldState.h"

#include "World/ECS/Components/AnimationComponents.h"
#include "World/Resources/AnimationClipResourceStore.h"

#include <utility>

namespace ECS
{
	EntityId GameWorldState::AddAnimationClip(AnimationClipResource&& clip, AnimationClipResourceStore& resources)
	{
		const Assets::CookedAssetId animationAssetId = clip.animationAssetId;
		const AnimationResourceHandle resource = resources.Add(std::move(clip));
		if (!resource.IsValid())
		{
			return EntityId::Invalid();
		}
		const EntityId entity = m_registry.Create();
		if (!entity.IsValid())
		{
			return EntityId::Invalid();
		}

		if (!m_registry.Add(entity, AnimationState{.Resource = resource, .AnimationAssetId = animationAssetId}))
		{
			m_registry.Destroy(entity);
			return EntityId::Invalid();
		}
		RecordChange(entity);
		return entity;
	}
}
