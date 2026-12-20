#include "World/GameWorldState.h"

#include "Assets/Public/Scene/Camera/SceneCameraEntry.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"

#include <cmath>

namespace ECS
{
	void GameWorldState::AddCamera(SceneCameraEntry&& entry, bool bActive)
	{
		const auto entity = m_registry.Create();
		m_registry.Cameras.Add({.Entity = entity, .Name = std::move(entry.name), .Description = entry.desc});
		if (bActive || !m_activeCamera.IsValid())
		{
			ApplyCommand(SetActiveCameraCommand{entity});
		}
	}

	bool GameWorldState::ApplyCommand(SetActiveCameraCommand command)
	{
		const auto* camera = m_registry.Cameras.Get(command.Entity);
		if (!camera || camera->Description.projectionKind != CameraProjectionKind::Perspective)
		{
			return false;
		}
		m_activeCamera = command.Entity;
		return true;
	}

	bool GameWorldState::ApplyCommand(const SetCameraDescriptionCommand& command)
	{
		auto* camera = m_registry.Cameras.Edit(command.Entity);
		if (!camera)
		{
			return false;
		}
		camera->Description = command.Value;
		camera->RollRadians = 0.0f;
		camera->LocalScale = {1.0f, 1.0f, 1.0f};
		return true;
	}

	void GameWorldState::UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
	{
		const auto* current = m_registry.Cameras.Get(m_activeCamera);
		if (!current)
		{
			return;
		}

		const auto& description = current->Description;
		CameraNavigationState pose{description.position, description.yawRadians, description.pitchRadians};
		if (CameraNavigation::Apply(intent, navigation, deltaSeconds, pose))
		{
			auto& camera = *m_registry.Cameras.Edit(m_activeCamera);
			camera.Description.position = pose.Position;
			camera.Description.yawRadians = std::remainder(pose.YawRadians, DirectX::XM_2PI);
			camera.Description.pitchRadians = pose.PitchRadians;
			camera.RollRadians = 0.0f;
		}
	}
}
