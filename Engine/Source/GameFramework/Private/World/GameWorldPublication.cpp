#include "World/GameWorldState.h"

namespace ECS
{
	WorldReadView::Storage& GameWorldState::EditScene()
	{
		if (m_scene.use_count() != 1)
		{
			m_scene = std::make_shared<WorldReadView::Storage>(*m_scene);
		}
		return *m_scene;
	}

	WorldReadView GameWorldState::AcquireReadView(std::uint64_t generation)
	{
		return WorldReadView(m_scene, generation);
	}
}
