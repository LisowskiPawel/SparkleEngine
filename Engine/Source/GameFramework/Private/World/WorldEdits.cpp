// Applies edits to the world state and refreshes the snapshots clients read.

#include "World/GameWorldState.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <utility>

// A snapshot a client still holds stays as it was: the game thread edits a copy.
WorldReadView::Storage& GameWorldState::EditScene()
{
	if (m_scene.use_count() != 1)
	{
		m_scene = std::make_shared<WorldReadView::Storage>(*m_scene);
	}
	return *m_scene;
}

WorldReadView GameWorldState::AcquireReadView(std::uint64_t generation) const
{
	return WorldReadView(m_scene, generation);
}

bool GameWorldState::ApplyEdit(WorldEditPayload payload)
{
	return std::visit([this](auto&& command) { return ApplyCommand(std::move(command)); }, std::move(payload));
}

bool GameWorldState::ApplyCommand(SetActiveCameraCommand command)
{
	const EntityId::Slot index = m_scene->Cameras.Find(command.Entity);
	if (index == EntityId::InvalidSlot)
	{
		return false;
	}
	if (m_scene->ActiveCamera != index)
	{
		EditScene().ActiveCamera = index;
	}
	return true;
}

bool GameWorldState::ApplyCommand(const SetCameraDescriptionCommand& command)
{
	const EntityId::Slot index = m_scene->Cameras.Find(command.Entity);
	if (index == EntityId::InvalidSlot)
	{
		return false;
	}
	WorldCameraReadData& camera = EditScene().Cameras.EditAt(index);
	camera.Description = command.Value;
	camera.RollRadians = 0.0f;
	camera.LocalScale = {1.0f, 1.0f, 1.0f};
	return true;
}

// Lights keep only what a transform of translation, rotation and scale can express.
void GameWorldState::NormalizeLightTransform(SceneLightDesc& light) noexcept
{
	const Transform local(DirectX::XMLoadFloat4x4(&light.common.worldTransform));
	DirectX::XMStoreFloat4x4(&light.common.worldTransform, local.GetWorldMatrix());
}

bool GameWorldState::ApplyCommand(AddLightCommand&& command)
{
	AddLight(std::move(command.Value));
	return true;
}

bool GameWorldState::ApplyCommand(SetLightDescriptionCommand&& command)
{
	const EntityId::Slot index = m_scene->Lights.Find(command.Entity);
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
	if (const EntityId::Slot mesh = m_scene->Meshes.Find(command.Entity); mesh != EntityId::InvalidSlot)
	{
		EditScene().Meshes.EditAt(mesh).LocalTransform = command.Value;
		m_meshChanged[mesh] = true;
	}
	else if (const EntityId::Slot light = m_scene->Lights.Find(command.Entity); light != EntityId::InvalidSlot)
	{
		DirectX::XMStoreFloat4x4(&EditScene().Lights.EditAt(light).Description.common.worldTransform, command.Value.GetWorldMatrix());
	}
	else if (const EntityId::Slot index = m_scene->Cameras.Find(command.Entity); index != EntityId::InvalidSlot)
	{
		WorldCameraReadData& camera = EditScene().Cameras.EditAt(index);
		const DirectX::XMFLOAT3 rotation = command.Value.GetRotationEuler();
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
	if (const EntityId::Slot mesh = m_scene->Meshes.Find(command.Entity); mesh != EntityId::InvalidSlot)
	{
		EditScene().Meshes.EditAt(mesh).bVisible = command.bValue;
		m_meshChanged[mesh] = true;
	}
	else if (const EntityId::Slot light = m_scene->Lights.Find(command.Entity); light != EntityId::InvalidSlot)
	{
		EditScene().Lights.EditAt(light).Description.common.bVisible = command.bValue;
	}
	else if (const EntityId::Slot index = m_scene->Cameras.Find(command.Entity); index != EntityId::InvalidSlot)
	{
		EditScene().Cameras.EditAt(index).bVisible = command.bValue;
	}
	else
	{
		return false;
	}
	return true;
}

bool GameWorldState::ApplyCommand(SetSkyEnvironmentCommand&& command)
{
	const auto isAvailable = [](const std::string& texturePath)
	{
		return texturePath.empty() || Filesystem::ResolveCookedTexturePath(texturePath);
	};
	const bool bFirstAvailable = !command.Value || isAvailable(command.Value->image.texturePath);
	const bool bSecondAvailable = !command.Value || isAvailable(command.Value->secondImage.texturePath);
	const bool bNextAvailable = !command.Value || isAvailable(command.Value->nextTexturePath);
	const bool bDrawnAvailable = bFirstAvailable && bSecondAvailable;
	if (!bDrawnAvailable || !bNextAvailable)
	{
		return false;
	}
	EditScene().Sky = std::move(command.Value);
	m_bSkyDirty = true;
	return true;
}
