#include "GameFramework/Public/World/WorldReadView.h"
#include "World/Publication/WorldReadViewStorage.h"

#include <algorithm>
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

std::uint64_t WorldReadView::GetGeneration() const noexcept
{
	return m_generation;
}

const WorldCameraReadData* WorldReadView::GetActiveCamera() const noexcept
{
	if (!m_storage || !m_storage->ActiveCamera.IsValid())
	{
		return nullptr;
	}
	const auto cameras = GetCameras();
	const auto active = std::ranges::find(cameras, m_storage->ActiveCamera, &WorldCameraReadData::Entity);
	return active == cameras.end() ? nullptr : &*active;
}

std::span<const WorldCameraReadData> WorldReadView::GetCameras() const noexcept
{
	return m_storage && m_storage->Cameras ? std::span(*m_storage->Cameras) : std::span<const WorldCameraReadData>{};
}

std::span<const WorldLightReadData> WorldReadView::GetLights() const noexcept
{
	return m_storage && m_storage->Lights ? std::span(*m_storage->Lights) : std::span<const WorldLightReadData>{};
}

std::span<const WorldMeshReadData> WorldReadView::GetMeshes() const noexcept
{
	return m_storage && m_storage->Meshes ? std::span(*m_storage->Meshes) : std::span<const WorldMeshReadData>{};
}

const std::optional<SkyEnvironment>& WorldReadView::GetSkyEnvironment() const noexcept
{
	static const std::optional<SkyEnvironment> Empty;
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
