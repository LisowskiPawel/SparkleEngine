#include "Scene/EditorSceneSession.h"

#include <algorithm>
#include <utility>

EditorSceneSession::EditorSceneSession(EditorSceneSource source, EditorTransactionHistory::SubmitFunction submit) :
	m_source(std::move(source)),
	m_history(std::move(submit))
{
	Refresh();
}

void EditorSceneSession::Refresh()
{
	if (!m_source.AcquireReadView)
	{
		return;
	}

	WorldReadView view = m_source.AcquireReadView();
	if (!view.IsValid() || m_world.SharesSnapshotWith(view))
	{
		return;
	}

	const bool bWorldChanged = m_world.GetGeneration() != view.GetGeneration();
	m_materialVariants = m_source.MaterialVariants ? m_source.MaterialVariants() : WorldMaterialVariantView{};
	m_world = std::move(view);
	m_history.InvalidateForWorldGeneration(m_world.GetGeneration());
	if (bWorldChanged || !Contains(m_selection))
	{
		const auto cameras = m_world.GetCameras();
		m_selection = cameras.empty() ? SceneObjectSelection{} : SceneObjectSelection{SceneObjectType::Camera, cameras.front().Entity};
	}
}

template <typename T> static const T* FindByEntity(std::span<const T> values, EntityId entity) noexcept
{
	const auto iterator = std::ranges::lower_bound(values, entity, {}, &T::Entity);
	return iterator != values.end() && iterator->Entity == entity ? &*iterator : nullptr;
}

const WorldCameraReadData* EditorSceneSession::FindCamera(EntityId entity) const noexcept
{
	return FindByEntity(m_world.GetCameras(), entity);
}

const WorldLightReadData* EditorSceneSession::FindLight(EntityId entity) const noexcept
{
	return FindByEntity(m_world.GetLights(), entity);
}

const WorldMeshReadData* EditorSceneSession::FindMesh(EntityId entity) const noexcept
{
	return FindByEntity(m_world.GetMeshes(), entity);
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
		const auto* active = m_world.GetActiveCamera();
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
		const auto& before = m_world.GetSkyEnvironment();
		SkyEnvironment after = before.value_or(SkyEnvironment{});
		after.bEnabled = before && !before->bEnabled;
		m_history.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{before});
	}
	else if (Contains(selection))
	{
		m_history.Execute(SetEntityVisibilityCommand{selection.Entity, !bWasVisible}, SetEntityVisibilityCommand{selection.Entity, bWasVisible});
	}
}
