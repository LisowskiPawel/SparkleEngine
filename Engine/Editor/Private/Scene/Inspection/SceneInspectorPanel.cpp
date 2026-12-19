#include "Scene/Inspection/SceneInspectorPanel.h"

#include "Scene/Inspection/SceneCameraInspector.h"
#include "Scene/Inspection/SceneLightInspector.h"
#include "Scene/Inspection/SceneMaterialVariantInspector.h"
#include "Scene/Inspection/SceneMeshInspector.h"
#include "Scene/Inspection/SceneSkyInspector.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"
#include "Icons/EditorIcon.h"

#include <algorithm>
#include <optional>

#include <imgui.h>

SceneInspectorPanel::SceneInspectorPanel(EditorSceneSession& scene, float widthPixels) noexcept :
    m_scene(scene),
    m_widthPixels(widthPixels)
{
}

static void DrawSelectionHeader(const SceneObjectPresentation::Entry& entry)
{
	ImGui::TextUnformatted(EditorIcons::GetEditorIconGlyph(entry.Icon));
	ImGui::SameLine();
	const std::string_view label = entry.GetLabel();
	ImGui::TextUnformatted(label.data(), label.data() + label.size());
	ImGui::TextDisabled("%s", entry.TypeLabel);
}

void SceneInspectorPanel::BuildSelectionInspector()
{
	const EditorSceneModel& model = m_scene.GetModel();
	const WorldReadView& world = model.GetWorld();
	const SceneObjectSelection& selection = m_scene.GetSelection();
	EditorTransactionHistory& history = m_scene.GetHistory();
	switch (selection.Type)
	{
		case SceneObjectType::Camera:
			if (const WorldCameraReadData* camera = model.FindCamera(selection.Entity))
			{
				const auto index = static_cast<std::size_t>(camera - world.GetCameras().data());
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*camera, index));
				SceneCameraInspector::Build(*camera, history);
			}
			break;
		case SceneObjectType::Light:
			if (const WorldLightReadData* light = model.FindLight(selection.Entity))
			{
				const auto index = static_cast<std::size_t>(light - world.GetLights().data());
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*light, index));
				SceneLightInspector::Build(light->Description, light->Entity, history);
			}
			break;
		case SceneObjectType::Sky:
			DrawSelectionHeader(SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment(), 0));
			SceneSkyInspector::Build(world.GetSkyEnvironment(), history);
			break;
		case SceneObjectType::Mesh:
			if (const WorldMeshReadData* mesh = model.FindMesh(selection.Entity))
			{
				const auto index = static_cast<std::size_t>(mesh - world.GetMeshes().data());
				DrawSelectionHeader(SceneObjectPresentation::BuildEntry(*mesh, index));
				SceneMeshInspector::Build(*mesh, history);
			}
			break;
		case SceneObjectType::None:
		default:
			ImGui::TextDisabled("Select an object from the scene outliner to inspect its properties.");
			break;
	}
}

void SceneInspectorPanel::BuildEditStatus() noexcept
{
	EditorTransactionHistory& history = m_scene.GetHistory();
	const std::optional<WorldEditResult>& result = history.GetLastResult();
	if (!result || result->IsAccepted())
	{
		return;
	}

	ImGui::TextWrapped("Edit not applied: %s", result->Message.c_str());
	if (ImGui::SmallButton("Dismiss edit failure"))
	{
		history.DismissLastResult();
	}
}

void SceneInspectorPanel::BeginWindow(float topInsetPixels) noexcept
{
	ImGuiIO& io = ImGui::GetIO();

	constexpr float kMinWidth = 320.0f;
	const float kMaxWidth = (std::max) (kMinWidth + 1.0f, io.DisplaySize.x * 0.7f);
	m_widthPixels = std::clamp(m_widthPixels, kMinWidth, kMaxWidth);
	const float panelHeight = (std::max) (1.0f, io.DisplaySize.y - topInsetPixels);

	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - m_widthPixels, topInsetPixels), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(m_widthPixels, panelHeight), ImGuiCond_Once);
	ImGui::SetNextWindowSizeConstraints(ImVec2(kMinWidth, panelHeight), ImVec2(kMaxWidth, panelHeight));

	ImGui::Begin("Inspector", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);

	m_widthPixels = ImGui::GetWindowWidth();
}

void SceneInspectorPanel::BuildUI(float topInsetPixels, bool bDisableInteraction)
{
	BeginWindow(topInsetPixels);

	if (!m_scene.GetModel().GetWorld().IsValid())
	{
		ImGui::TextDisabled("Scene inspector unavailable");
		ImGui::End();
		return;
	}

	ImGui::BeginDisabled(bDisableInteraction);
	BuildEditStatus();
	ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.45f);
	BuildSelectionInspector();
	ImGui::PopItemWidth();

	const auto& variants = m_scene.GetModel().GetMaterialVariants();
	if (!variants.Names.empty())
	{
		SceneMaterialVariantInspector::Build(variants, m_scene.GetHistory());
	}

	ImGui::EndDisabled();

	ImGui::End();
}
