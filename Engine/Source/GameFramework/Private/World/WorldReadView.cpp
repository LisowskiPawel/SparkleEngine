// Exposes one immutable snapshot of the world's cameras, lights, meshes and sky.

#include "GameFramework/Public/World/WorldReadView.h"

#include "World/WorldReadViewStorage.h"

#include <utility>

Transform WorldCameraReadData::GetLocalTransform() const noexcept
{
	auto localTransform = Transform(Description.Position, {Description.PitchRadians, Description.YawRadians, RollRadians}, LocalScale);
	return localTransform;
}

WorldReadView::WorldReadView(std::shared_ptr<const Storage> storage, std::uint64_t generation) noexcept :
	m_storage(std::move(storage)),
	m_generation(generation)
{
}

const WorldCameraReadData* WorldReadView::GetActiveCamera() const noexcept
{
	const auto activeCamera = m_storage ? &m_storage->Cameras.GetComponents()[m_storage->ActiveCamera] : nullptr;
	return activeCamera;
}

std::span<const WorldCameraReadData> WorldReadView::GetCameras() const noexcept
{
	const auto cameras = m_storage ? m_storage->Cameras.GetComponents() : std::span<const WorldCameraReadData>{};
	return cameras;
}

std::span<const WorldLightReadData> WorldReadView::GetLights() const noexcept
{
	const auto lights = m_storage ? m_storage->Lights.GetComponents() : std::span<const WorldLightReadData>{};
	return lights;
}

std::span<const WorldMeshReadData> WorldReadView::GetMeshes() const noexcept
{
	const auto meshes = m_storage ? m_storage->Meshes.GetComponents() : std::span<const WorldMeshReadData>{};
	return meshes;
}

const std::optional<SceneSkyDesc>& WorldReadView::GetSkyEnvironment() const noexcept
{
	static const std::optional<SceneSkyDesc> Empty;
	auto& skyEnvironment = m_storage ? m_storage->Sky : Empty;
	return skyEnvironment;
}
