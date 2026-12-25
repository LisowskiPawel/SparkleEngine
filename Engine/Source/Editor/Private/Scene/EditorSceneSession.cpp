// The editor's working view of the world: what the user currently sees, has selected and can undo.

#include "Scene/EditorSceneSession.h"

#include <algorithm>
#include <utility>

EditorSceneSession::EditorSceneSession(std::function<WorldReadView()> acquireReadView, EditorTransactionHistory::SubmitFunction submit) :
	m_acquireReadView(std::move(acquireReadView)),
	m_history(std::move(submit))
{
	Refresh();
}

void EditorSceneSession::Refresh()
{
	WorldReadView view = m_acquireReadView();
	if (!view.IsValid() || m_world.SharesSnapshotWith(view))
	{
		return;
	}

	const bool bWorldChanged = m_world.GetGeneration() != view.GetGeneration();
	m_world = std::move(view);
	m_history.InvalidateForWorldGeneration(m_world.GetGeneration());
	if (bWorldChanged || !Contains(m_selection))
	{
		const std::span<const WorldCameraReadData> cameras = m_world.GetCameras();
		m_selection = cameras.empty() ? SceneObjectSelection{} : SceneObjectSelection{SceneObjectType::Camera, cameras.front().Entity};
	}
}

// The lookups rely on the world listing its objects in ascending entity order.
const WorldCameraReadData* EditorSceneSession::FindCamera(EntityId entity) const noexcept
{
	const std::span<const WorldCameraReadData> cameras = m_world.GetCameras();
	const auto camera = std::ranges::lower_bound(cameras, entity, {}, &WorldCameraReadData::Entity);
	return camera != cameras.end() && camera->Entity == entity ? &*camera : nullptr;
}

const WorldLightReadData* EditorSceneSession::FindLight(EntityId entity) const noexcept
{
	const std::span<const WorldLightReadData> lights = m_world.GetLights();
	const auto light = std::ranges::lower_bound(lights, entity, {}, &WorldLightReadData::Entity);
	return light != lights.end() && light->Entity == entity ? &*light : nullptr;
}

const WorldMeshReadData* EditorSceneSession::FindMesh(EntityId entity) const noexcept
{
	const std::span<const WorldMeshReadData> meshes = m_world.GetMeshes();
	const auto mesh = std::ranges::lower_bound(meshes, entity, {}, &WorldMeshReadData::Entity);
	return mesh != meshes.end() && mesh->Entity == entity ? &*mesh : nullptr;
}

bool EditorSceneSession::Contains(const SceneObjectSelection& selection) const noexcept
{
	switch (selection.Type)
	{
		case SceneObjectType::Camera:
			return FindCamera(selection.Entity) != nullptr;
		case SceneObjectType::Light:
			return FindLight(selection.Entity) != nullptr;
		case SceneObjectType::Mesh:
			return FindMesh(selection.Entity) != nullptr;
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
