// Exposes one immutable snapshot of the world's cameras, lights, meshes and sky.

#include "GameFramework/Public/World/WorldReadView.h"

#include "World/WorldReadViewStorage.h"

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
	return m_storage ? &m_storage->Cameras.GetComponents()[m_storage->ActiveCamera] : nullptr;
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
	return m_storage ? m_storage->Sky : Empty;
}
