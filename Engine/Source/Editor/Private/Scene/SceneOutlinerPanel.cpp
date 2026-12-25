// The scene outliner: lets the user find, select and hide the objects of the open level.

#include "Scene/SceneOutlinerPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Icons/EditorGlyphs.h"
#include "Scene/EditorSceneSession.h"
#include "EditorWorkspaceLayout.h"

#include <cfloat>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

SceneOutlinerPanel::SceneOutlinerPanel(EditorSceneSession& scene) noexcept :
	m_scene(scene)
{
}

void SceneOutlinerPanel::BuildToolbar()
{
	ImGui::SetNextItemWidth(-FLT_MIN);
	static const std::string searchHint = EditorGlyphs::Label(EditorGlyphs::Search, "Search scene");
	ImGui::InputTextWithHint("##SceneFilter", searchHint.c_str(), &m_filterText);

	constexpr const char* filters[] = {"All", "Cameras", "Lights", "Meshes"};
	int filter = static_cast<int>(m_activeFilter);
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::Combo("##ObjectTypes", &filter, filters, IM_ARRAYSIZE(filters));
	m_activeFilter = static_cast<SceneOutlinerFilter>(filter);
}

bool SceneOutlinerPanel::BeginSection(SceneOutlinerFilter filter, const char* label) const
{
	const bool bShown = m_activeFilter == SceneOutlinerFilter::All || m_activeFilter == filter;
	const std::string heading = EditorGlyphs::Label(EditorGlyphs::FolderOpen, label);
	return bShown && ImGui::CollapsingHeader(heading.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
}

void SceneOutlinerPanel::DrawEntry(const SceneObjectPresentation::Entry& entry)
{
	const bool bLabelMatches = Strings::ContainsIgnoreCase(entry.Label, m_filterText);
	const bool bMatchesSearch = bLabelMatches || Strings::ContainsIgnoreCase(entry.TypeLabel, m_filterText);
	if (!bMatchesSearch)
	{
		return;
	}

	const SceneObjectSelection& selection = entry.Selection;
	const float inset = ImGui::GetStyle().IndentSpacing * 0.5f;
	ImGui::PushID(static_cast<int>(selection.Type));
	ImGui::PushID(static_cast<int>(selection.Entity.GetSlot()));
	ImGui::Indent(inset);

	static const std::string visible = EditorGlyphs::Label(EditorGlyphs::EyeVisible, "###Visibility");
	static const std::string hidden = EditorGlyphs::Label(EditorGlyphs::EyeHidden, "###Visibility");
	const std::string& visibility = entry.bVisible ? visible : hidden;
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
	const bool bToggleVisibility = ImGui::SmallButton(visibility.c_str());
	ImGui::PopStyleColor();
	if (bToggleVisibility)
	{
		m_scene.ToggleVisibility(selection, entry.bVisible);
	}
	ImGui::SetItemTooltip("%s", entry.bVisible ? "Hide object" : "Show object");
	ImGui::SameLine();

	const ImVec2 rowSize(0.0f, ImGui::GetTextLineHeight());
	if (ImGui::Selectable("##Object", m_scene.GetSelection() == selection, ImGuiSelectableFlags_None, rowSize))
	{
		m_scene.Select(selection);
	}
	if (ImGui::IsItemVisible())
	{
		const ImVec2 textPosition = ImGui::GetItemRectMin();
		const ImU32 textColor = ImGui::GetColorU32(entry.bVisible ? ImGuiCol_Text : ImGuiCol_TextDisabled);
		ImDrawList* draw = ImGui::GetWindowDrawList();
		draw->AddText(textPosition, textColor, entry.Glyph);
		const ImVec2 labelPosition(textPosition.x + ImGui::CalcTextSize(entry.Glyph).x + ImGui::GetStyle().ItemInnerSpacing.x, textPosition.y);
		draw->AddText(labelPosition, textColor, entry.Label.c_str());
	}
	ImGui::SetItemTooltip("%s (%s)", entry.Label.c_str(), entry.TypeLabel);

	ImGui::Unindent(inset);
	ImGui::PopID();
	ImGui::PopID();
}

void SceneOutlinerPanel::BuildSceneRows()
{
	const WorldReadView& world = m_scene.GetWorld();
	if (ImGui::BeginChild("Objects"))
	{
		if (BeginSection(SceneOutlinerFilter::Cameras, "Cameras"))
		{
			const std::span<const WorldCameraReadData> cameras = world.GetCameras();
			for (std::size_t index = 0; index < cameras.size(); ++index)
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(cameras[index], index);
				DrawEntry(entry);
			}
		}
		if (BeginSection(SceneOutlinerFilter::All, "Sky"))
		{
			const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment());
			DrawEntry(entry);
		}
		if (BeginSection(SceneOutlinerFilter::Lights, "Lights"))
		{
			const std::span<const WorldLightReadData> lights = world.GetLights();
			for (std::size_t index = 0; index < lights.size(); ++index)
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(lights[index], index);
				DrawEntry(entry);
			}
		}
		if (BeginSection(SceneOutlinerFilter::Meshes, "Meshes"))
		{
			const std::span<const WorldMeshReadData> meshes = world.GetMeshes();
			for (std::size_t index = 0; index < meshes.size(); ++index)
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(meshes[index], index);
				DrawEntry(entry);
			}
		}
	}
	ImGui::EndChild();
}

void SceneOutlinerPanel::BuildUI(float topInsetPixels, float& widthPixels, bool bDisableInteraction)
{
	EditorWorkspaceLayout::BeginScenePanel("Scene Outliner", ScenePanelSide::Left, topInsetPixels, widthPixels);
	ImGui::SeparatorText("Scene Outliner");
	if (!m_scene.GetWorld().IsValid())
	{
		ImGui::TextDisabled("Scene outliner unavailable");
		ImGui::End();
		return;
	}

	ImGui::BeginDisabled(bDisableInteraction);
	BuildToolbar();
	BuildSceneRows();
	ImGui::EndDisabled();

	ImGui::End();
}
