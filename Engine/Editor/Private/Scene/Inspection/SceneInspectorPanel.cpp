#include "Scene/Inspection/SceneInspectorPanel.h"

#include "Icons/EditorGlyphs.h"
#include "Scene/Inspection/SceneLightInspector.h"
#include "Scene/Inspection/SceneObjectProperties.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"
#include "Workspace/EditorWorkspaceLayout.h"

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

static void DrawSkyProperties(const std::optional<SceneSkyDesc>& current, EditorTransactionHistory& transactionHistory)
{
	if (!ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	bool bOverride = current.has_value();
	if (ImGui::Checkbox("Override Default", &bOverride))
	{
		const auto edited = bOverride ? std::optional(SceneSkyDesc{}) : std::nullopt;
		transactionHistory.Execute(SetSkyEnvironmentCommand{edited}, SetSkyEnvironmentCommand{current});
		return;
	}
	if (!current)
	{
		return;
	}

	SceneSkyDesc after = *current;
	if (EditSkyRendering(after))
	{
		transactionHistory.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{current}, SceneEditInteraction::Continuous);
	}
}

static void DrawMaterialVariants(const WorldMaterialVariantView& variants, EditorTransactionHistory& history)
{
	if (variants.Names.empty() || !ImGui::CollapsingHeader("Material Variants", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	ImGui::SetNextItemWidth(-1.0f);
	const char* preview = variants.Active < variants.Names.size() ? variants.Names[variants.Active].c_str() : "Select Variant";
	if (!ImGui::BeginCombo("##SceneMaterialVariant", preview))
	{
		return;
	}
	for (std::size_t index = 0; index < variants.Names.size(); ++index)
	{
		const bool bSelected = index == variants.Active;
		if (ImGui::Selectable(variants.Names[index].c_str(), bSelected) && !bSelected)
		{
			history.Execute(SetMaterialVariantCommand{static_cast<MaterialVariantIndex>(index)}, SetMaterialVariantCommand{variants.Active});
		}
		if (bSelected)
		{
			ImGui::SetItemDefaultFocus();
		}
	}
	ImGui::EndCombo();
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
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*camera, camera - world.GetCameras().data()));
				DrawCameraProperties(*camera, history);
			}
			break;
		case SceneObjectType::Light:
			if (const WorldLightReadData* light = scene.FindLight(selection.Entity))
			{
				const auto entry = SceneObjectPresentation::BuildEntry(*light, light - world.GetLights().data());
				DrawSelectionHeader(entry);
				DrawLightProperties(light->Description, light->Entity, entry.TypeLabel, history);
			}
			break;
		case SceneObjectType::Sky:
			DrawSelectionHeader(SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment(), 0));
			DrawSkyProperties(world.GetSkyEnvironment(), history);
			break;
		case SceneObjectType::Mesh:
			if (const WorldMeshReadData* mesh = scene.FindMesh(selection.Entity))
			{
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*mesh, mesh - world.GetMeshes().data()));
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
	const auto& failure = history.GetEditFailure();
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
	EditorWorkspaceLayout::BeginScenePanel("Inspector", EditorWorkspaceLayout::ScenePanelSide::Right, topInsetPixels, widthPixels);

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

	DrawMaterialVariants(scene.GetWorld().GetMaterialVariants(), scene.GetHistory());

	ImGui::EndDisabled();

	ImGui::End();
}
