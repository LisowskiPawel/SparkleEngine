#include "World/GameWorldState.h"

#include "Assets/Public/Scene/Camera/SceneCameraEntry.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"

#include <cmath>

namespace ECS
{
	void GameWorldState::AddCamera(SceneCameraEntry&& entry, bool bActive)
	{
		const auto entity = CreateEntity();
		EditScene().Cameras.Add({.Entity = entity, .Name = std::move(entry.name), .Description = entry.desc});
		if (bActive || !m_scene->ActiveCamera.IsValid())
		{
			ApplyCommand(SetActiveCameraCommand{entity});
		}
	}

	bool GameWorldState::ApplyCommand(SetActiveCameraCommand command)
	{
		const auto* camera = m_scene->Cameras.Get(command.Entity);
		if (!camera || camera->Description.projectionKind != CameraProjectionKind::Perspective)
		{
			return false;
		}
		if (m_scene->ActiveCamera != command.Entity)
		{
			EditScene().ActiveCamera = command.Entity;
		}
		return true;
	}

	bool GameWorldState::ApplyCommand(const SetCameraDescriptionCommand& command)
	{
		const auto index = m_scene->Cameras.Find(command.Entity);
		if (index == EntityId::InvalidSlot)
		{
			return false;
		}
		auto& camera = EditScene().Cameras.EditAt(index);
		camera.Description = command.Value;
		camera.RollRadians = 0.0f;
		camera.LocalScale = {1.0f, 1.0f, 1.0f};
		return true;
	}

	void GameWorldState::UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
	{
		const auto index = m_scene->Cameras.Find(m_scene->ActiveCamera);
		if (index == EntityId::InvalidSlot)
		{
			return;
		}

		const auto& description = m_scene->Cameras.GetComponents()[index].Description;
		CameraNavigationState pose{description.position, description.yawRadians, description.pitchRadians};
		if (CameraNavigation::Apply(intent, navigation, deltaSeconds, pose))
		{
			auto& camera = EditScene().Cameras.EditAt(index);
			camera.Description.position = pose.Position;
			camera.Description.yawRadians = std::remainder(pose.YawRadians, DirectX::XM_2PI);
			camera.Description.pitchRadians = pose.PitchRadians;
			camera.RollRadians = 0.0f;
		}
	}
}
