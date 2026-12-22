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

	WorldReadView GameWorldState::AcquireEmptyReadView(std::uint64_t generation) noexcept
	{
		static const WorldReadView::Storage empty;
		return WorldReadView(std::shared_ptr<const WorldReadView::Storage>(std::shared_ptr<const WorldReadView::Storage>{}, &empty), generation);
	}
}
