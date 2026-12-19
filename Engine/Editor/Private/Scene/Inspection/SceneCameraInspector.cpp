#include "Scene/Inspection/SceneCameraInspector.h"

#include "Scene/Inspection/SceneObjectProperties.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Widgets/UiDetailsWidgets.h"
#include "World/WorldReadView.h"

#include <imgui.h>

static void DrawCameraLens(const WorldCameraReadData& camera, EditorTransactionHistory& history)
{
	using EditorWidgets::EditDetailsFloat;
	if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	const CameraDesc defaults;
	CameraDesc draft = camera.Description;
	bool bChanged = EditDetailsFloat("Field of View (deg)", draft.fovYDegrees, 0.1f, 1.0f, 179.0f, "%.1f", &defaults.fovYDegrees);
	bChanged |= EditDetailsFloat("Near Clip (m)", draft.nearZ, 0.01f, 0.001f, draft.farZ, "%.3f", &defaults.nearZ);
	bChanged |= EditDetailsFloat("Far Clip (m)", draft.farZ, 1.0f, draft.nearZ, 100000.0f, "%.3f", &defaults.farZ);
	ImGui::Text("Aspect Ratio: %.3f", camera.AspectRatio);
	if (bChanged)
	{
		history.Execute(SetCameraDescriptionCommand{camera.Entity, draft}, SetCameraDescriptionCommand{camera.Entity, camera.Description}, SceneEditInteraction::Continuous);
	}
}

void SceneCameraInspector::Build(const WorldCameraReadData& camera, EditorTransactionHistory& history)
{
	SceneObjectProperties::DrawTransform(camera.Entity, camera.LocalTransform, {0.0f, 0.0f, -4.0f}, history);
	DrawCameraLens(camera, history);
	SceneObjectProperties::DrawVisibility(camera.Entity, camera.bVisible, history);
}
