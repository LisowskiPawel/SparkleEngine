#include "Scene/SceneOutlinerPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Icons/EditorGlyphs.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"
#include "Workspace/EditorWorkspaceLayout.h"

#include <cfloat>
#include <string>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

SceneOutlinerPanel::SceneOutlinerPanel(EditorSceneSession& scene, float widthPixels) noexcept :
	m_scene(scene),
	m_widthPixels(widthPixels)
{
}

void SceneOutlinerPanel::BuildToolbar()
{
	ImGui::SetNextItemWidth(-FLT_MIN);
	static const std::string searchHint = EditorGlyphs::Label(EditorGlyphs::Search, "Search scene");
	ImGui::InputTextWithHint("##SceneFilter", searchHint.c_str(), &m_filterText);

	constexpr const char* filters[] = {"All", "Cameras", "Lights", "Meshes"};
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::Combo("##ObjectTypes", &m_activeFilter, filters, IM_ARRAYSIZE(filters));
}

template <typename T> void SceneOutlinerPanel::DrawEntrySection(SceneOutlinerFilter filter, const char* label, std::span<const T> entries)
{
	if (m_activeFilter != static_cast<int>(SceneOutlinerFilter::All) && m_activeFilter != static_cast<int>(filter))
	{
		return;
	}

	const std::string heading = EditorGlyphs::Label(EditorGlyphs::FolderOpen, label);
	if (!ImGui::CollapsingHeader(heading.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	const float inset = ImGui::GetStyle().IndentSpacing * 0.5f;
	ImGui::Indent(inset);
	for (std::size_t index = 0; index < entries.size(); ++index)
	{
		const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(entries[index], index);
		if (MatchesFilter(entry))
		{
			DrawSelectionEntry(entry);
		}
	}
	ImGui::Unindent(inset);
}

bool SceneOutlinerPanel::MatchesFilter(const SceneObjectPresentation::Entry& entry) const noexcept
{
	const bool bLabelMatches = Strings::ContainsIgnoreCase(entry.GetLabel(), m_filterText);
	return bLabelMatches || Strings::ContainsIgnoreCase(entry.TypeLabel, m_filterText);
}

void SceneOutlinerPanel::DrawSelectionEntry(const SceneObjectPresentation::Entry& entry)
{
	const auto& selection = entry.Selection;
	ImGui::PushID(static_cast<int>(selection.Type));
	ImGui::PushID(static_cast<int>(selection.Entity.GetSlot()));
	ImGui::PushID(static_cast<int>(selection.Entity.GetGeneration()));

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

	const std::string_view label = entry.GetLabel();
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
		draw->AddText(labelPosition, textColor, label.data(), label.data() + label.size());
	}
	ImGui::SetItemTooltip("%.*s (%s)", static_cast<int>(label.size()), label.data(), entry.TypeLabel);

	ImGui::PopID();
	ImGui::PopID();
	ImGui::PopID();
}

void SceneOutlinerPanel::BuildSceneRows()
{
	const WorldReadView& world = m_scene.GetWorld();
	if (ImGui::BeginChild("Objects"))
	{
		DrawEntrySection(SceneOutlinerFilter::Cameras, "Cameras", world.GetCameras());
		DrawEntrySection(SceneOutlinerFilter::All, "Sky", std::span(&world.GetSkyEnvironment(), 1));
		DrawEntrySection(SceneOutlinerFilter::Lights, "Lights", world.GetLights());
		DrawEntrySection(SceneOutlinerFilter::Meshes, "Meshes", world.GetMeshes());
	}
	ImGui::EndChild();
}

void SceneOutlinerPanel::BuildUI(float topInsetPixels, bool bDisableInteraction)
{
	EditorWorkspaceLayout::BeginScenePanel("Scene Outliner", EditorWorkspaceLayout::ScenePanelSide::Left, topInsetPixels, m_widthPixels);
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
