#include "World/GameWorldState.h"

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/WorldTransformConversion.h"

static ECS::Camera ToCameraData(const CameraDesc& desc, float aspectRatio) noexcept
{
	return ECS::Camera{.FovYDegrees = desc.fovYDegrees, .NearZ = desc.nearZ, .FarZ = desc.farZ, .AspectRatio = aspectRatio, .ProjectionKind = desc.projectionKind};
}

namespace ECS
{
	void GameWorldState::AddCamera(SceneCameraEntry&& entry, bool bActive)
	{
		const EntityId entity = m_registry.Create();

		Transform transform(entry.desc.position, {entry.desc.pitchRadians, entry.desc.yawRadians, 0.0f});
		const LocalTransform local = WorldTransformConversion::ToLocal(transform);
		const Camera camera = ToCameraData(entry.desc, 16.0f / 9.0f);

		m_registry.Add(entity, local);
		m_registry.Add(entity, camera);
		m_registry.Add(entity, Visibility{});
		m_registry.Add(entity, Name{std::move(entry.name)});
		if (bActive || !m_activeCamera.IsValid())
		{
			SetActiveCamera(entity);
		}
	}

	bool GameWorldState::IsCamera(EntityId entity) const noexcept
	{
		return m_registry.Get<Camera>(entity) != nullptr;
	}

	bool GameWorldState::SetActiveCamera(EntityId entity) noexcept
	{
		const Camera* selected = m_registry.Get<Camera>(entity);
		if (selected == nullptr || selected->ProjectionKind != CameraProjectionKind::Perspective)
		{
			return false;
		}
		if (entity == m_activeCamera)
		{
			return true;
		}
		RecordChange(m_activeCamera);
		m_activeCamera = entity;
		RecordChange(entity);
		return true;
	}

	void GameWorldState::WriteCameraDesc(EntityId entity, const CameraDesc& desc) noexcept
	{
		auto& camera = *m_registry.GetMutable<Camera>(entity);
		camera = ToCameraData(desc, camera.AspectRatio);
		const Transform transform(desc.position, {desc.pitchRadians, desc.yawRadians, 0.0f});
		WriteTransform(entity, transform);
	}
}
