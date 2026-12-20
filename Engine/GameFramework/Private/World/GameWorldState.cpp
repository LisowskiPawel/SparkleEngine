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

	void GameWorldState::WriteSkyEnvironment(std::optional<SkyEnvironment> environment) noexcept
	{
		m_skyEnvironment = std::move(environment);
		m_bSkyChanged = true;
	}

	static void NormalizeLightTransform(SceneLightDesc& desc) noexcept
	{
		const Transform local(DirectX::XMLoadFloat4x4(&desc.common.worldTransform));
		DirectX::XMStoreFloat4x4(&desc.common.worldTransform, local.GetWorldMatrix());
	}

	void GameWorldState::AddLight(SceneLightDesc&& desc)
	{
		NormalizeLightTransform(desc);
		m_lights.Add({CreateEntity(), std::move(desc)});
	}

	bool GameWorldState::ApplyCommand(SetLightDescriptionCommand&& command)
	{
		auto* light = m_lights.Edit(command.Entity);
		if (!light)
		{
			return false;
		}
		NormalizeLightTransform(command.Value);
		light->Description = std::move(command.Value);
		return true;
	}

	bool GameWorldState::ApplyCommand(const SetLocalTransformCommand& command)
	{
		if (auto* mesh = m_meshes.Edit(command.Entity))
		{
			mesh->LocalTransform = command.Value;
			const auto meshIndex = mesh - m_meshes.GetComponents().data();
			m_meshFrame[meshIndex].bTransformDirty = true;
		}
		else if (auto* light = m_lights.Edit(command.Entity))
		{
			DirectX::XMStoreFloat4x4(&light->Description.common.worldTransform, command.Value.GetWorldMatrix());
		}
		else if (auto* camera = m_cameras.Edit(command.Entity))
		{
			const auto rotation = command.Value.GetRotationEuler();
			camera->Description.position = command.Value.GetTranslation();
			camera->Description.pitchRadians = rotation.x;
			camera->Description.yawRadians = rotation.y;
			camera->RollRadians = rotation.z;
			camera->LocalScale = command.Value.GetScale();
		}
		else
		{
			return false;
		}
		return true;
	}

	bool GameWorldState::ApplyCommand(SetEntityVisibilityCommand command)
	{
		if (auto* mesh = m_meshes.Edit(command.Entity))
		{
			mesh->bVisible = command.bValue;
		}
		else if (auto* light = m_lights.Edit(command.Entity))
		{
			light->Description.common.bVisible = command.bValue;
		}
		else if (auto* camera = m_cameras.Edit(command.Entity))
		{
			camera->bVisible = command.bValue;
		}
		else
		{
			return false;
		}
		return true;
	}
}
