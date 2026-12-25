// The inspector: lets the user view and edit the properties of the selected scene object.

#include "Scene/Inspection/SceneInspectorPanel.h"

#include "Icons/EditorGlyphs.h"
#include "Scene/Inspection/SceneLightInspector.h"
#include "Scene/Inspection/SceneTransformProperties.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"
#include "EditorWorkspaceLayout.h"

#include <optional>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

static void DrawSelectionHeader(const SceneObjectPresentation::Entry& entry)
{
	ImGui::SeparatorText(EditorGlyphs::Label(entry.Glyph, entry.Label).c_str());
	ImGui::TextDisabled("%s", entry.TypeLabel);
}

static void DrawCameraProperties(const WorldCameraReadData& camera, EditorTransactionHistory& history)
{
	DrawTransformProperties(camera.Entity, camera.GetLocalTransform(), history);
	if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	CameraDesc draft = camera.Description;
	bool bChanged = ImGui::DragFloat("Field of View (deg)", &draft.fovYDegrees, 0.1f, 1.0f, 179.0f, "%.1f");
	bChanged |= ImGui::DragFloat("Near Clip (m)", &draft.nearZ, 0.01f, 0.001f, draft.farZ, "%.3f");
	bChanged |= ImGui::DragFloat("Far Clip (m)", &draft.farZ, 1.0f, draft.nearZ, 100000.0f, "%.3f");
	if (bChanged)
	{
		history.Execute(SetCameraDescriptionCommand{camera.Entity, draft}, SetCameraDescriptionCommand{camera.Entity, camera.Description}, SceneEditInteraction::Continuous);
	}
}

static void DrawMeshProperties(const WorldMeshReadData& mesh, EditorTransactionHistory& history)
{
	DrawTransformProperties(mesh.Entity, mesh.LocalTransform, history);
	if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("Asset ID: %llu", static_cast<unsigned long long>(mesh.MeshAssetId));
		if (mesh.Material.IsValid())
		{
			ImGui::Text("Material: %u", mesh.Material.GetIndex());
		}
	}
}

static bool EditSkyRendering(SceneSkyDesc& sky)
{
	bool bChanged = ImGui::ColorEdit3("Color", &sky.color.x, ImGuiColorEditFlags_Float);
	bChanged |= ImGui::DragFloat("Brightness", &sky.brightness, 0.01f, 0.0f, 0.0f, "%.3f");
	bChanged |= ImGui::InputText("Texture", &sky.texturePath);
	return bChanged;
}

static void DrawSkyProperties(const std::optional<SceneSkyDesc>& current, EditorTransactionHistory& history)
{
	if (!ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	bool bOverride = current.has_value();
	if (ImGui::Checkbox("Override Default", &bOverride))
	{
		const std::optional<SceneSkyDesc> edited = bOverride ? std::optional(SceneSkyDesc{}) : std::nullopt;
		history.Execute(SetSkyEnvironmentCommand{edited}, SetSkyEnvironmentCommand{current});
		return;
	}
	if (!current)
	{
		return;
	}

	SceneSkyDesc after = *current;
	if (EditSkyRendering(after))
	{
		history.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{current}, SceneEditInteraction::Continuous);
	}
}

static void DrawSelection(EditorSceneSession& scene)
{
	const WorldReadView& world = scene.GetWorld();
	const SceneObjectSelection& selection = scene.GetSelection();
	EditorTransactionHistory& history = scene.GetHistory();
	switch (selection.Type)
	{
		case SceneObjectType::Camera:
			if (const WorldCameraReadData* camera = scene.FindCamera(selection.Entity))
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*camera, camera - world.GetCameras().data());
				DrawSelectionHeader(entry);
				DrawCameraProperties(*camera, history);
			}
			break;
		case SceneObjectType::Light:
			if (const WorldLightReadData* light = scene.FindLight(selection.Entity))
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*light, light - world.GetLights().data());
				DrawSelectionHeader(entry);
				DrawLightProperties(light->Description, light->Entity, entry.TypeLabel, history);
			}
			break;
		case SceneObjectType::Sky:
		{
			const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment());
			DrawSelectionHeader(entry);
			DrawSkyProperties(world.GetSkyEnvironment(), history);
			break;
		}
		case SceneObjectType::Mesh:
			if (const WorldMeshReadData* mesh = scene.FindMesh(selection.Entity))
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*mesh, mesh - world.GetMeshes().data());
				DrawSelectionHeader(entry);
				DrawMeshProperties(*mesh, history);
			}
			break;
		case SceneObjectType::None:
		default:
			ImGui::TextDisabled("Select an object from the scene outliner to inspect its properties.");
			break;
	}
}

static void DrawEditFailure(EditorTransactionHistory& history)
{
	const std::optional<std::string>& failure = history.GetEditFailure();
	if (!failure)
	{
		return;
	}

	ImGui::TextWrapped("Edit not applied: %s", failure->c_str());
	if (ImGui::SmallButton("Dismiss edit failure"))
	{
		history.DismissEditFailure();
	}
}

void DrawSceneInspector(EditorSceneSession& scene, float topInsetPixels, float& widthPixels, bool bDisableInteraction)
{
	EditorWorkspaceLayout::BeginScenePanel("Inspector", ScenePanelSide::Right, topInsetPixels, widthPixels);
	if (!scene.GetWorld().IsValid())
	{
		ImGui::TextDisabled("Scene inspector unavailable");
		ImGui::End();
		return;
	}

	ImGui::BeginDisabled(bDisableInteraction);
	DrawEditFailure(scene.GetHistory());
	ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.45f);
	DrawSelection(scene);
	ImGui::PopItemWidth();
	ImGui::EndDisabled();

	ImGui::End();
}
