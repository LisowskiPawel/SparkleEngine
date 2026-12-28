// The editor's working view of the world: what the user currently sees, has selected and can undo.

#include "Scene/EditorSceneSession.h"

#include "GameFramework/Public/World/GameWorld.h"

#include <utility>

EditorSceneSession::EditorSceneSession(GameWorld& gameWorld) :
	m_gameWorld(gameWorld),
	m_history(gameWorld, m_world)
{
}

bool EditorSceneSession::Refresh()
{
	WorldReadView view = m_gameWorld.AcquireReadView();
	const bool bSkipUpdate = !view.IsValid() || m_world.SharesSnapshotWith(view);
	if (bSkipUpdate)
	{
		return false;
	}

	const bool bLevelReplaced = m_world.GetGeneration() != view.GetGeneration();
	const WorldCameraReadData* previousCamera = m_world.GetActiveCamera();
	const EntityId previousCameraEntity = previousCamera ? previousCamera->Entity : EntityId{};
	m_world = std::move(view);
	const WorldCameraReadData* camera = m_world.GetActiveCamera();
	const EntityId cameraEntity = camera ? camera->Entity : EntityId{};
	if (bLevelReplaced)
	{
		m_history.Reset();
	}

	const bool bClearSelection = bLevelReplaced || !Contains(m_selection);
	if (bClearSelection)
	{
		m_selection = camera ? SceneObjectSelection{SceneObjectType::Camera, cameraEntity} : SceneObjectSelection{};
	}

	const bool bRefresh = bLevelReplaced || cameraEntity != previousCameraEntity;
	return bRefresh;
}

bool EditorSceneSession::Contains(const SceneObjectSelection& selection) const noexcept
{
	switch (selection.Type)
	{
		case SceneObjectType::Camera:
		{
			const auto& cameras = m_world.GetCameras();
			const bool bHasCamera = FindSceneObject(cameras, selection.Entity) != nullptr;
			return bHasCamera;
		}

		case SceneObjectType::Light:
		{
			const auto& lights = m_world.GetLights();
			const bool bHasLight = FindSceneObject(lights, selection.Entity) != nullptr;
			return bHasLight;
		}

		case SceneObjectType::Mesh:
		{
			const auto& meshes = m_world.GetMeshes();
			const bool bHasMeshe = FindSceneObject(meshes, selection.Entity) != nullptr;
			return bHasMeshe;
		}

		case SceneObjectType::Sky:
		{
			const bool bContains = m_world.IsValid();
			return bContains;
		}

		default:
			return false;
	}
}

void EditorSceneSession::Select(const SceneObjectSelection& selection)
{
	const bool bContains = Contains(selection);
	if (!bContains)
	{
		return;
	}

	const bool bSelectionDiffers = m_selection != selection;
	if (bSelectionDiffers)
	{
		m_history.FinishInteraction();
	}

	m_selection = selection;

	const bool bIsCamera = selection.Type == SceneObjectType::Camera;
	if (bIsCamera)
	{
		const WorldCameraReadData* active = m_world.GetActiveCamera();
		const bool bDifferentCamera = active && active->Entity != selection.Entity;
		if (bDifferentCamera)
		{
			m_history.Execute(SetActiveCameraCommand{selection.Entity}, SetActiveCameraCommand{active->Entity});
		}
	}
}

void EditorSceneSession::ToggleVisibility(const SceneObjectSelection& selection, bool bWasVisible)
{
	const bool bSkySelected = selection.Type == SceneObjectType::Sky && m_world.IsValid();
	if (bSkySelected)
	{
		const std::optional<SceneSkyDesc>& before = m_world.GetSkyEnvironment();
		SceneSkyDesc after = before.value_or(SceneSkyDesc{});
		after.bEnabled = before && !before->bEnabled;
		m_history.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{before});
	}
	else
	{
		const bool bContains = Contains(selection);
		if (bContains)
		{
			m_history.Execute(SetEntityVisibilityCommand{selection.Entity, !bWasVisible}, SetEntityVisibilityCommand{selection.Entity, bWasVisible});
		}
	}
}
