#include "Scene/SceneOutlinerPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"
#include "Icons/EditorIcon.h"

#include <algorithm>
#include <cfloat>
#include <string>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

struct OutlinerFilterOption final
{
	const char* Label;
	SceneOutlinerFilter Filter;
};

SceneOutlinerPanel::SceneOutlinerPanel(EditorSceneSession& scene, float widthPixels) noexcept :
    m_scene(scene),
    m_widthPixels(widthPixels)
{
}

void SceneOutlinerPanel::BuildToolbar()
{
	ImGui::SetNextItemWidth(-FLT_MIN);
	const std::string searchHint = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Search, "Search scene");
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

	if (!ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	for (std::size_t index = 0; index < entries.size(); ++index)
	{
		const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(entries[index], index);
		if (MatchesFilter(entry))
		{
			DrawSelectionEntry(entry);
		}
	}
}

bool SceneOutlinerPanel::MatchesFilter(const SceneObjectPresentation::Entry& entry) const noexcept
{
	const bool bLabelMatches = Strings::ContainsIgnoreCase(entry.GetLabel(), m_filterText);
	return bLabelMatches || Strings::ContainsIgnoreCase(entry.TypeLabel, m_filterText);
}

void SceneOutlinerPanel::DrawSelectionEntry(const SceneObjectPresentation::Entry& entry)
{
	using EditorIcons::EditorIcon;
	const auto& selection = entry.Selection;
	ImGui::PushID(static_cast<int>(selection.Type));
	ImGui::PushID(static_cast<int>(selection.Entity.GetSlot()));
	ImGui::PushID(static_cast<int>(selection.Entity.GetGeneration()));

	const auto visibility = entry.bVisible ? EditorIcon::EyeVisible : EditorIcon::EyeHidden;
	if (ImGui::SmallButton(EditorIcons::GetEditorIconGlyph(visibility)))
	{
		m_scene.ToggleVisibility(selection);
	}
	ImGui::SetItemTooltip("%s", entry.bVisible ? "Hide object" : "Show object");
	ImGui::SameLine();

	ImGui::TextUnformatted(EditorIcons::GetEditorIconGlyph(entry.Icon));
	ImGui::SameLine();
	const std::string_view label = entry.GetLabel();
	const ImVec2 rowSize(0.0f, ImGui::GetTextLineHeight());
	if (ImGui::Selectable("##Object", m_scene.GetSelection() == selection, ImGuiSelectableFlags_None, rowSize))
	{
		m_scene.Select(selection);
	}
	const ImVec2 textPosition = ImGui::GetItemRectMin();
	const ImU32 textColor = ImGui::GetColorU32(entry.bVisible ? ImGuiCol_Text : ImGuiCol_TextDisabled);
	ImGui::GetWindowDrawList()->AddText(textPosition, textColor, label.data(), label.data() + label.size());
	ImGui::SetItemTooltip("%.*s (%s)", static_cast<int>(label.size()), label.data(), entry.TypeLabel);

	ImGui::PopID();
	ImGui::PopID();
	ImGui::PopID();
}

void SceneOutlinerPanel::BeginWindow(float topInsetPixels) noexcept
{
	ImGuiIO& io = ImGui::GetIO();

	constexpr float kMinWidth = 220.0f;
	const float kMaxWidth = (std::max) (kMinWidth + 1.0f, io.DisplaySize.x * 0.5f);
	m_widthPixels = std::clamp(m_widthPixels, kMinWidth, kMaxWidth);
	const float panelHeight = (std::max) (1.0f, io.DisplaySize.y - topInsetPixels);

	ImGui::SetNextWindowPos(ImVec2(0.0f, topInsetPixels), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(m_widthPixels, panelHeight), ImGuiCond_Once);
	ImGui::SetNextWindowSizeConstraints(ImVec2(kMinWidth, panelHeight), ImVec2(kMaxWidth, panelHeight));

	ImGui::Begin("Scene Outliner", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);

	m_widthPixels = ImGui::GetWindowWidth();
}

void SceneOutlinerPanel::BuildSceneRows()
{
	const EditorSceneModel& model = m_scene.GetModel();
	if (ImGui::BeginChild("Objects"))
	{
		DrawEntrySection(SceneOutlinerFilter::Cameras, "Cameras", model.GetWorld().GetCameras());
		DrawEntrySection(SceneOutlinerFilter::All, "Sky", std::span(&model.GetWorld().GetSkyEnvironment(), 1));
		DrawEntrySection(SceneOutlinerFilter::Lights, "Lights", model.GetWorld().GetLights());
		DrawEntrySection(SceneOutlinerFilter::Meshes, "Meshes", model.GetWorld().GetMeshes());
	}
	ImGui::EndChild();
}

void SceneOutlinerPanel::BuildUI(float topInsetPixels, bool bDisableInteraction)
{
	BeginWindow(topInsetPixels);
	ImGui::SeparatorText("Scene Outliner");

	if (!m_scene.GetModel().GetWorld().IsValid())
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
