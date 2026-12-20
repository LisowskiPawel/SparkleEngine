#include "World/GameWorldState.h"

#include "World/Publication/WorldReadViewStorage.h"

namespace ECS
{
	void GameWorldState::PublishReadView()
	{
		auto cameras = m_cameras.Share();
		auto lights = m_lights.Share();
		auto meshes = m_meshes.Share();
		const auto previous = m_publishedReadView.load(std::memory_order_relaxed);
		if (previous && !m_bSkyChanged)
		{
			const bool bSameObjects = previous->Meshes == meshes && previous->Lights == lights;
			const bool bSameCameras = previous->Cameras == cameras && previous->ActiveCamera == m_activeCamera;
			if (bSameObjects && bSameCameras && previous->ActiveMaterialVariant == m_activeMaterialVariant)
			{
				return;
			}
		}

		auto next = std::make_shared<WorldReadView::Storage>(
			std::move(cameras),
			std::move(lights),
			std::move(meshes),
			m_activeCamera,
			m_skyEnvironment,
			m_materialVariantNames,
			m_activeMaterialVariant);
		m_publishedReadView.store(std::move(next), std::memory_order_release);
		m_bSkyChanged = false;
	}

	WorldReadView GameWorldState::AcquireReadView(std::uint64_t generation) const noexcept
	{
		return WorldReadView(m_publishedReadView.load(std::memory_order_acquire), generation);
	}

	WorldReadView GameWorldState::AcquireEmptyReadView(std::uint64_t generation) noexcept
	{
		static const WorldReadView::Storage empty;
		return WorldReadView(std::shared_ptr<const WorldReadView::Storage>(std::shared_ptr<const WorldReadView::Storage>{}, &empty), generation);
	}
}
