#include "PCH.h"
#include "World/GameWorldState.h"

namespace ECS
{
	void GameWorldState::PrepareTransformWork()
	{
		const std::span<const EntityId> dirty = PrepareDirtyTransforms();
		m_transformWork.assign(dirty.begin(), dirty.end());
	}
}
