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
	const std::string_view label = entry.GetLabel();
	const std::string heading = EditorGlyphs::Label(entry.Glyph, label);
	ImGui::SeparatorText(heading.c_str());
	ImGui::TextDisabled("%s", entry.TypeLabel);
}

static void DrawCameraProperties(const WorldCameraReadData& camera, EditorTransactionHistory& history)
{
	SceneObjectProperties::DrawTransform(camera.Entity, camera.GetLocalTransform(), history);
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
	SceneObjectProperties::DrawTransform(mesh.Entity, mesh.LocalTransform, history);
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
	float color[3] = {sky.color.x, sky.color.y, sky.color.z};
	bool bChanged = ImGui::ColorEdit3("Color", color, ImGuiColorEditFlags_Float);
	if (bChanged)
	{
		sky.color = {color[0], color[1], color[2]};
	}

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
	const std::size_t variantCount = variants.Names.size();
	if (variants.Names.empty() || !ImGui::CollapsingHeader("Material Variants", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	const MaterialVariantIndex activeVariantIndex = variants.Active;
	const char* preview = activeVariantIndex < variantCount ? variants.Names[activeVariantIndex].c_str() : "Select Variant";

	ImGui::SetNextItemWidth(-1.0f);
	if (ImGui::BeginCombo("##SceneMaterialVariant", preview))
	{
		for (std::size_t variantIndex = 0; variantIndex < variantCount; ++variantIndex)
		{
			const std::string& variantName = variants.Names[variantIndex];
			const bool bSelected = variantIndex == activeVariantIndex;
			if (ImGui::Selectable(variantName.c_str(), bSelected) && !bSelected)
			{
				const MaterialVariantIndex selected = static_cast<MaterialVariantIndex>(variantIndex);
				history.Execute(SetMaterialVariantCommand{selected}, SetMaterialVariantCommand{activeVariantIndex});
			}

			if (bSelected)
			{
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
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
				const auto index = static_cast<std::size_t>(camera - world.GetCameras().data());
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*camera, index));
				DrawCameraProperties(*camera, history);
			}
			break;
		case SceneObjectType::Light:
			if (const WorldLightReadData* light = scene.FindLight(selection.Entity))
			{
				const auto index = static_cast<std::size_t>(light - world.GetLights().data());
				const auto entry = SceneObjectPresentation::BuildEntry(*light, index);
				DrawSelectionHeader(entry);
				SceneLightInspector::Build(light->Description, light->Entity, entry.TypeLabel, history);
			}
			break;
		case SceneObjectType::Sky:
			DrawSelectionHeader(SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment(), 0));
			DrawSkyProperties(world.GetSkyEnvironment(), history);
			break;
		case SceneObjectType::Mesh:
			if (const WorldMeshReadData* mesh = scene.FindMesh(selection.Entity))
			{
				const auto index = static_cast<std::size_t>(mesh - world.GetMeshes().data());
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*mesh, index));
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
