#include "World/GameWorldState.h"

#include "Core/Public/Diagnostics/Error.h"
#include "World/Loading/LevelInstallation.h"

namespace ECS
{
	GameWorldState::GameWorldState() = default;
	GameWorldState::~GameWorldState() noexcept = default;

	EntityId GameWorldState::CreateEntity()
	{
		if (m_nextEntitySlot == EntityId::InvalidSlot)
		{
			throw Diagnostics::Error("The level exceeds the entity capacity.");
		}
		return EntityId(m_nextEntitySlot++);
	}

	static void NormalizeLightTransform(SceneLightDesc& desc) noexcept
	{
		const Transform local(DirectX::XMLoadFloat4x4(&desc.common.worldTransform));
		DirectX::XMStoreFloat4x4(&desc.common.worldTransform, local.GetWorldMatrix());
	}

	void GameWorldState::AddLight(SceneLightDesc&& desc)
	{
		NormalizeLightTransform(desc);
		EditScene().Lights.Add({CreateEntity(), std::move(desc)});
	}

	bool GameWorldState::ApplyCommand(SetLightDescriptionCommand&& command)
	{
		const auto index = m_scene->Lights.Find(command.Entity);
		if (index == EntityId::InvalidSlot)
		{
			return false;
		}
		NormalizeLightTransform(command.Value);
		EditScene().Lights.EditAt(index).Description = std::move(command.Value);
		return true;
	}

	bool GameWorldState::ApplyCommand(const SetLocalTransformCommand& command)
	{
		if (const auto mesh = m_scene->Meshes.Find(command.Entity); mesh != EntityId::InvalidSlot)
		{
			EditScene().Meshes.EditAt(mesh).LocalTransform = command.Value;
			m_meshFrame[mesh].bTransformDirty = true;
		}
		else if (const auto light = m_scene->Lights.Find(command.Entity); light != EntityId::InvalidSlot)
		{
			DirectX::XMStoreFloat4x4(&EditScene().Lights.EditAt(light).Description.common.worldTransform, command.Value.GetWorldMatrix());
		}
		else if (const auto index = m_scene->Cameras.Find(command.Entity); index != EntityId::InvalidSlot)
		{
			auto& camera = EditScene().Cameras.EditAt(index);
			const auto rotation = command.Value.GetRotationEuler();
			camera.Description.position = command.Value.GetTranslation();
			camera.Description.pitchRadians = rotation.x;
			camera.Description.yawRadians = rotation.y;
			camera.RollRadians = rotation.z;
			camera.LocalScale = command.Value.GetScale();
		}
		else
		{
			return false;
		}
		return true;
	}

	bool GameWorldState::ApplyCommand(SetEntityVisibilityCommand command)
	{
		if (const auto mesh = m_scene->Meshes.Find(command.Entity); mesh != EntityId::InvalidSlot)
		{
			EditScene().Meshes.EditAt(mesh).bVisible = command.bValue;
		}
		else if (const auto light = m_scene->Lights.Find(command.Entity); light != EntityId::InvalidSlot)
		{
			EditScene().Lights.EditAt(light).Description.common.bVisible = command.bValue;
		}
		else if (const auto index = m_scene->Cameras.Find(command.Entity); index != EntityId::InvalidSlot)
		{
			EditScene().Cameras.EditAt(index).bVisible = command.bValue;
		}
		else
		{
			return false;
		}
		return true;
	}
}
