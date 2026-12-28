// Applies edits to the world state and refreshes the snapshots clients read.

#include "World/GameWorldState.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <utility>

// A snapshot a client still holds stays as it was: the game thread edits a copy.
WorldReadView::Storage& GameWorldState::EditScene()
{
	const bool bUseCountDiffers = m_scene.use_count() != 1;
	if (bUseCountDiffers)
	{
		m_scene = std::make_shared<WorldReadView::Storage>(*m_scene);
	}

	return *m_scene;
}

WorldReadView GameWorldState::AcquireReadView(std::uint64_t generation) const
{
	auto acquireReadView = WorldReadView(m_scene, generation);
	return acquireReadView;
}

bool GameWorldState::ApplyEdit(WorldEditPayload payload)
{
	const bool bApplyEdit = std::visit(
		[this](auto&& command)
		{
			auto result = ApplyCommand(std::move(command));
			return result;
		},
		std::move(payload));
	return bApplyEdit;
}

bool GameWorldState::ApplyCommand(SetActiveCameraCommand command)
{
	const EntityId::Slot index = m_scene->Cameras.Find(command.Entity);
	const bool bHasIndex = index == EntityId::InvalidSlot;
	if (bHasIndex)
	{
		return false;
	}

	const bool bActiveCameraDiffers = m_scene->ActiveCamera != index;
	if (bActiveCameraDiffers)
	{
		EditScene().ActiveCamera = index;
	}

	return true;
}

bool GameWorldState::ApplyCommand(const SetCameraDescriptionCommand& command)
{
	const EntityId::Slot index = m_scene->Cameras.Find(command.Entity);
	const bool bHasIndex = index == EntityId::InvalidSlot;
	if (bHasIndex)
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
	const Transform local(DirectX::XMLoadFloat4x4(&light.Common.WorldTransform));
	const auto& worldMatrix = local.GetWorldMatrix();
	DirectX::XMStoreFloat4x4(&light.Common.WorldTransform, worldMatrix);
}

bool GameWorldState::ApplyCommand(AddLightCommand&& command)
{
	AddLight(std::move(command.Value));
	return true;
}

bool GameWorldState::ApplyCommand(SetLightDescriptionCommand&& command)
{
	const EntityId::Slot index = m_scene->Lights.Find(command.Entity);
	const bool bHasIndex = index == EntityId::InvalidSlot;
	if (bHasIndex)
	{
		return false;
	}

	NormalizeLightTransform(command.Value);
	EditScene().Lights.EditAt(index).Description = std::move(command.Value);

	return true;
}

bool GameWorldState::ApplyCommand(const SetLocalTransformCommand& command)
{
	{
		const EntityId::Slot mesh = m_scene->Meshes.Find(command.Entity);
		const bool bHasMesh = mesh != EntityId::InvalidSlot;
		if (bHasMesh)
		{
			EditScene().Meshes.EditAt(mesh).LocalTransform = command.Value;
			m_meshChanged[mesh] = true;
		}
		else
		{
			const EntityId::Slot light = m_scene->Lights.Find(command.Entity);
			const bool bHasLight = light != EntityId::InvalidSlot;
			if (bHasLight)
			{
				const auto& worldMatrix = command.Value.GetWorldMatrix();
				DirectX::XMStoreFloat4x4(&EditScene().Lights.EditAt(light).Description.Common.WorldTransform, worldMatrix);
			}
			else
			{
				const EntityId::Slot index = m_scene->Cameras.Find(command.Entity);
				const bool bHasIndex = index != EntityId::InvalidSlot;
				if (bHasIndex)
				{
					WorldCameraReadData& camera = EditScene().Cameras.EditAt(index);
					const DirectX::XMFLOAT3 rotation = command.Value.GetRotationEuler();

					camera.Description.Position = command.Value.GetTranslation();
					camera.Description.PitchRadians = rotation.x;
					camera.Description.YawRadians = rotation.y;
					camera.RollRadians = rotation.z;
					camera.LocalScale = command.Value.GetScale();
				}
				else
				{
					return false;
				}
			}
		}
	}

	return true;
}

bool GameWorldState::ApplyCommand(SetEntityVisibilityCommand command)
{
	{
		const EntityId::Slot mesh = m_scene->Meshes.Find(command.Entity);
		const bool bHasMesh = mesh != EntityId::InvalidSlot;
		if (bHasMesh)
		{
			EditScene().Meshes.EditAt(mesh).bVisible = command.bValue;
			m_meshChanged[mesh] = true;
		}
		else
		{
			const EntityId::Slot light = m_scene->Lights.Find(command.Entity);
			const bool bHasLight = light != EntityId::InvalidSlot;
			if (bHasLight)
			{
				EditScene().Lights.EditAt(light).Description.Common.bVisible = command.bValue;
			}
			else
			{
				const EntityId::Slot index = m_scene->Cameras.Find(command.Entity);
				const bool bHasIndex = index != EntityId::InvalidSlot;
				if (bHasIndex)
				{
					EditScene().Cameras.EditAt(index).bVisible = command.bValue;
				}
				else
				{
					return false;
				}
			}
		}
	}

	return true;
}

bool GameWorldState::ApplyCommand(SetSkyEnvironmentCommand&& command)
{
	const auto isAvailable = [](const std::string& texturePath)
	{
		const bool bMatches = texturePath.empty() || Filesystem::ResolveCookedTexturePath(texturePath);
		return bMatches;
	};

	const bool bFirstAvailable = !command.Value || isAvailable(command.Value->Image.TexturePath);
	const bool bSecondAvailable = !command.Value || isAvailable(command.Value->SecondImage.TexturePath);
	const bool bNextAvailable = !command.Value || isAvailable(command.Value->NextTexturePath);
	const bool bDrawnAvailable = bFirstAvailable && bSecondAvailable;
	const bool bMissingPose = !bDrawnAvailable || !bNextAvailable;
	if (bMissingPose)
	{
		return false;
	}

	EditScene().Sky = std::move(command.Value);
	m_bSkyDirty = true;

	return true;
}
