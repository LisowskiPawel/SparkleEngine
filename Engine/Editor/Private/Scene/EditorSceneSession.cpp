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
	if (!view.IsValid())
	{
		return;
	}

	if (m_model.GetWorld().SharesSnapshotWith(view))
	{
		return;
	}

	const std::uint64_t worldGeneration = view.GetGeneration();
	WorldMaterialVariantView materialVariants = m_source.MaterialVariants ? m_source.MaterialVariants() : WorldMaterialVariantView{};
	const bool bWorldChanged = m_model.GetWorld().IsValid() && m_model.GetWorld().GetGeneration() != worldGeneration;
	m_model = EditorSceneModel(std::move(view), std::move(materialVariants));
	m_history.InvalidateForWorldGeneration(worldGeneration);
	SynchronizeSelection(bWorldChanged);
}

void EditorSceneSession::SynchronizeSelection(bool bWorldChanged) noexcept
{
	if (!bWorldChanged && m_model.Contains(m_selection))
	{
		return;
	}

	const auto cameras = m_model.GetWorld().GetCameras();
	m_selection = cameras.empty() ? SceneObjectSelection{} : SceneObjectSelection{SceneObjectType::Camera, cameras.front().Entity};
}

void EditorSceneSession::Select(const SceneObjectSelection& selection)
{
	if (!m_model.Contains(selection))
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
		const auto cameras = m_model.GetWorld().GetCameras();
		const auto active = std::ranges::find(cameras, true, &WorldCameraReadData::bActive);
		if (active != cameras.end() && active->Entity != selection.Entity)
		{
			m_history.Execute(SetActiveCameraCommand{selection.Entity}, SetActiveCameraCommand{active->Entity});
		}
	}
}

void EditorSceneSession::ToggleVisibility(const SceneObjectSelection& selection)
{
	if (selection.Type == SceneObjectType::Light)
	{
		if (const auto* light = m_model.FindLight(selection.Entity))
		{
			SceneLightDesc after = light->Description;
			after.common.bVisible = !after.common.bVisible;
			m_history.Execute(SetLightDescriptionCommand{selection.Entity, std::move(after)}, SetLightDescriptionCommand{selection.Entity, light->Description});
		}
	}
	else if (selection.Type == SceneObjectType::Sky && m_model.GetWorld().IsValid())
	{
		const auto& before = m_model.GetWorld().GetSkyEnvironment();
		SkyEnvironment after = before.value_or(SkyEnvironment{});
		after.bEnabled = before && !before->bEnabled;
		m_history.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{before});
	}
	else if (const auto visibility = m_model.ReadVisibility(selection))
	{
		m_history.Execute(SetEntityVisibilityCommand{selection.Entity, !*visibility}, SetEntityVisibilityCommand{selection.Entity, *visibility});
	}
}
