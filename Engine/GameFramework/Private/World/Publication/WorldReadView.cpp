#include "GameFramework/Public/World/WorldReadView.h"
#include "World/Publication/WorldReadViewStorage.h"

#include <utility>

Transform WorldCameraReadData::GetLocalTransform() const noexcept
{
	return Transform(Description.position, {Description.pitchRadians, Description.yawRadians, RollRadians}, LocalScale);
}

WorldReadView::WorldReadView(std::shared_ptr<const Storage> storage, std::uint64_t generation) noexcept :
    m_storage(std::move(storage)),
    m_generation(generation)
{
}

const WorldCameraReadData* WorldReadView::GetActiveCamera() const noexcept
{
	const bool bHasCamera = m_storage && m_storage->ActiveCamera != EntityId::InvalidSlot;
	return bHasCamera ? &m_storage->Cameras.GetComponents()[m_storage->ActiveCamera] : nullptr;
}

std::span<const WorldCameraReadData> WorldReadView::GetCameras() const noexcept
{
	return m_storage ? m_storage->Cameras.GetComponents() : std::span<const WorldCameraReadData>{};
}

std::span<const WorldLightReadData> WorldReadView::GetLights() const noexcept
{
	return m_storage ? m_storage->Lights.GetComponents() : std::span<const WorldLightReadData>{};
}

std::span<const WorldMeshReadData> WorldReadView::GetMeshes() const noexcept
{
	return m_storage ? m_storage->Meshes.GetComponents() : std::span<const WorldMeshReadData>{};
}

const std::optional<SceneSkyDesc>& WorldReadView::GetSkyEnvironment() const noexcept
{
	static const std::optional<SceneSkyDesc> Empty;
	return m_storage != nullptr ? m_storage->Sky : Empty;
}

WorldMaterialVariantView WorldReadView::GetMaterialVariants() const noexcept
{
	if (!m_storage || !m_storage->MaterialVariantNames)
	{
		return {};
	}
	return {*m_storage->MaterialVariantNames, m_storage->ActiveMaterialVariant};
}
