#include "World/GameWorldState.h"

#include "World/Publication/WorldReadViewStorage.h"

namespace ECS
{
	WorldReadView GameWorldState::AcquireReadView(std::uint64_t generation)
	{
		auto cameras = m_cameras.Share();
		auto lights = m_lights.Share();
		auto meshes = m_meshes.Share();
		if (m_readView)
		{
			const bool bSameRows = m_readView->Meshes == meshes && m_readView->Lights == lights && m_readView->Cameras == cameras;
			const bool bSameSelection = m_readView->ActiveCamera == m_activeCamera && m_readView->ActiveMaterialVariant == m_activeMaterialVariant;
			if (bSameRows && bSameSelection && m_readView->Sky == m_skyEnvironment)
			{
				return WorldReadView(m_readView, generation);
			}
		}

		m_readView = std::make_shared<WorldReadView::Storage>(
			std::move(cameras),
			std::move(lights),
			std::move(meshes),
			m_activeCamera,
			m_skyEnvironment,
			m_materialVariantNames,
			m_activeMaterialVariant);
		return WorldReadView(m_readView, generation);
	}

	WorldReadView GameWorldState::AcquireEmptyReadView(std::uint64_t generation) noexcept
	{
		static const WorldReadView::Storage empty;
		return WorldReadView(std::shared_ptr<const WorldReadView::Storage>(std::shared_ptr<const WorldReadView::Storage>{}, &empty), generation);
	}
}
