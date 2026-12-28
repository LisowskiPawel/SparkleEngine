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
	if (!view.IsValid() || m_world.SharesSnapshotWith(view))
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
	if (bLevelReplaced || !Contains(m_selection))
	{
		m_selection = camera ? SceneObjectSelection{SceneObjectType::Camera, cameraEntity} : SceneObjectSelection{};
	}
	return bLevelReplaced || cameraEntity != previousCameraEntity;
}

bool EditorSceneSession::Contains(const SceneObjectSelection& selection) const noexcept
{
	switch (selection.Type)
	{
		case SceneObjectType::Camera:
		{
			const auto& cameras = m_world.GetCameras();
			return FindSceneObject(cameras, selection.Entity) != nullptr;
		}
		case SceneObjectType::Light:
		{
			const auto& lights = m_world.GetLights();
			return FindSceneObject(lights, selection.Entity) != nullptr;
		}
		case SceneObjectType::Mesh:
		{
			const auto& meshes = m_world.GetMeshes();
			return FindSceneObject(meshes, selection.Entity) != nullptr;
		}
		case SceneObjectType::Sky:
			return m_world.IsValid();
		default:
			return false;
	}
}

void EditorSceneSession::Select(const SceneObjectSelection& selection)
{
	if (!Contains(selection))
	{
		return;
	}

	if (m_selection != selection)
	{
		m_history.FinishInteraction();
	}
	m_selection = selection;

	if (selection.Type == SceneObjectType::Camera)
	{
		const WorldCameraReadData* active = m_world.GetActiveCamera();
		if (active && active->Entity != selection.Entity)
		{
			m_history.Execute(SetActiveCameraCommand{selection.Entity}, SetActiveCameraCommand{active->Entity});
		}
	}
}

void EditorSceneSession::ToggleVisibility(const SceneObjectSelection& selection, bool bWasVisible)
{
	if (selection.Type == SceneObjectType::Sky && m_world.IsValid())
	{
		const std::optional<SceneSkyDesc>& before = m_world.GetSkyEnvironment();
		SceneSkyDesc after = before.value_or(SceneSkyDesc{});
		after.bEnabled = before && !before->bEnabled;
		m_history.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{before});
	}
	else if (Contains(selection))
	{
		m_history.Execute(SetEntityVisibilityCommand{selection.Entity, !bWasVisible}, SetEntityVisibilityCommand{selection.Entity, bWasVisible});
	}
}
