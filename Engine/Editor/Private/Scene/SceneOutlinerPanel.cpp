#include "PCH.h"
#include "Scene/SceneOutlinerPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"
#include "Style/SparkleUiPalette.h"
#include "Style/SparkleUiTheme.h"
#include "Icons/EditorIcon.h"
#include "Widgets/UiIconWidgets.h"
#include "Widgets/UiPanelWidgets.h"

#include <algorithm>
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

static void DrawOutlinerHeader()
{
	constexpr const char* subtitle = "Outliner";
	const ImVec2 start = ImGui::GetCursorScreenPos();
	const float width = ImGui::GetContentRegionAvail().x;
	const ImVec2 end(start.x + width, start.y + 24.0f);
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddRectFilled(start, end, SparkleUiPalette::PanelHeaderBackground());
	drawList->AddLine(ImVec2(start.x, end.y - 1.0f), ImVec2(end.x, end.y - 1.0f), SparkleUiPalette::PanelHeaderBorder());

	ImGui::InvisibleButton("##header_bar", ImVec2(width, 24.0f));
	const float textY = start.y + 3.0f;
	ImGui::SetCursorScreenPos(ImVec2(start.x + 8.0f, textY));
	ImGui::PushFont(SparkleUiTheme::GetHeadingFont());
	ImGui::TextUnformatted("Scene");
	ImGui::PopFont();

	const float subtitleWidth = ImGui::CalcTextSize(subtitle).x;
	const float subtitlePadding = 8.0f + ImGui::GetStyle().ScrollbarSize;
	ImGui::SetCursorScreenPos(ImVec2(end.x - subtitlePadding - subtitleWidth, textY));
	ImGui::PushFont(SparkleUiTheme::GetMonoFont());
	ImGui::TextDisabled("%s", subtitle);
	ImGui::PopFont();
	ImGui::SetCursorScreenPos(ImVec2(start.x, end.y + 4.0f));
}

void SceneOutlinerPanel::BuildToolbar() noexcept
{
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 3.0f));
	ImGui::SetNextItemWidth(-1.0f);
	const std::string searchHint = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Search, "Search actors, lights, meshes...");
	ImGui::InputTextWithHint("##SceneFilter", searchHint.c_str(), &m_filterText);

	ImGui::Spacing();
	static constexpr OutlinerFilterOption filters[] = {
	    {"All", SceneOutlinerFilter::All},
	    {"Camera", SceneOutlinerFilter::Cameras},
	    {"Light", SceneOutlinerFilter::Lights},
	    {"Mesh", SceneOutlinerFilter::Meshes}};

	for (const auto& option : filters)
	{
		if (&option != filters)
		{
			ImGui::SameLine(0.0f, 4.0f);
		}
		if (EditorWidgets::DrawFilterChip(option.Label, m_activeFilter == option.Filter))
		{
			m_activeFilter = option.Filter;
		}
	}
	ImGui::PopStyleVar();
}

template <typename T> void SceneOutlinerPanel::DrawEntrySection(SceneOutlinerFilter filter, const char* id, const char* label, const char* emptyText, std::span<const T> entries) noexcept
{
	if (m_activeFilter != SceneOutlinerFilter::All && m_activeFilter != filter)
	{
		return;
	}

	if (!DrawSectionRow(id, label, entries.size()))
	{
		return;
	}

	if (entries.empty())
	{
		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(1);
		ImGui::TextDisabled("%s", emptyText);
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
	if (m_filterText.empty())
	{
		return true;
	}
	const bool bLabelMatches = Strings::ContainsIgnoreCase(entry.GetLabel().data(), m_filterText);
	return bLabelMatches || Strings::ContainsIgnoreCase(entry.TypeLabel, m_filterText);
}

bool SceneOutlinerPanel::DrawSectionRow(const char* id, const char* label, std::size_t count) noexcept
{
	ImGui::TableNextRow();
	ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, SparkleUiPalette::SectionHeaderBackground());
	ImGui::TableSetColumnIndex(1);
	ImGui::PushID(id);
	const ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	const std::string sectionLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::FolderOpen, label);
	const bool bOpen = ImGui::TreeNodeEx("##section", flags, "%s (%zu)", sectionLabel.c_str(), count);
	ImGui::PopID();
	ImGui::TableSetColumnIndex(2);
	const std::string typeLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Folder, "Folder");
	ImVec4 folderColor = SparkleUiPalette::TextMuted();
	folderColor.w *= 0.58f;
	ImGui::PushStyleColor(ImGuiCol_Text, folderColor);
	ImGui::TextUnformatted(typeLabel.c_str());
	ImGui::PopStyleColor();
	return bOpen;
}

void SceneOutlinerPanel::DrawSelectionCell(const char* label, const SceneObjectSelection& selection, bool bIsSelected, int flags) noexcept
{
	if (bIsSelected)
	{
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	}
	const ImVec2 selectionSize(ImGui::GetContentRegionAvail().x, 0.0f);
	if (ImGui::Selectable(label, false, flags, selectionSize))
	{
		m_scene.Select(selection);
	}
	if (bIsSelected)
	{
		ImGui::PopStyleColor(2);
	}
}

void SceneOutlinerPanel::DrawSelectionEntry(const SceneObjectPresentation::Entry& entry) noexcept
{
	const char* label = entry.GetLabel().data();
	const char* typeLabel = entry.TypeLabel;
	const SceneObjectSelection& selection = entry.Selection;
	const bool bIsSelected = m_scene.GetSelection() == selection;
	const bool bIsVisible = entry.bVisible;
	ImGui::TableNextRow();
	if (bIsSelected)
	{
		const ImU32 selectionColor = ImGui::ColorConvertFloat4ToU32(SparkleUiPalette::SelectionOverlay());
		ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, selectionColor);
		ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, selectionColor);
	}
	ImGui::PushID(static_cast<int>(selection.Type));
	ImGui::PushID(static_cast<int>(selection.Entity.GetSlot()));
	ImGui::PushID(static_cast<int>(selection.Entity.GetGeneration()));
	ImGui::TableSetColumnIndex(0);
	if (EditorWidgets::DrawCenteredVisibilityIconButton("visibility", bIsVisible))
	{
		m_scene.ToggleVisibility(selection);
	}

	ImGui::TableSetColumnIndex(1);
	ImGui::Indent(16.0f);
	const EditorIcons::EditorIcon icon = SceneObjectPresentation::BuildSelectionIcon(selection, entry.LightKind);
	EditorWidgets::DrawEditorIcon(icon, !bIsSelected);
	if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
	{
		m_scene.Select(selection);
	}
	ImGui::SameLine(0.0f, 6.0f);
	if (!bIsVisible)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, SparkleUiPalette::TextMuted());
	}
	else if (bIsSelected)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, SparkleUiPalette::TextPrimary());
	}
	DrawSelectionCell(label, selection, bIsSelected, ImGuiSelectableFlags_SpanAllColumns);
	if (!bIsVisible || bIsSelected)
	{
		ImGui::PopStyleColor();
	}
	ImGui::Unindent(16.0f);
	ImGui::TableSetColumnIndex(2);
	ImVec4 mutedTypeColor = SparkleUiPalette::TextMuted();
	mutedTypeColor.w *= 0.62f;
	ImGui::PushStyleColor(ImGuiCol_Text, mutedTypeColor);
	ImGui::PushID("Type");
	DrawSelectionCell(typeLabel, selection, bIsSelected, 0);
	ImGui::PopID();
	ImGui::PopStyleColor();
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

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::Begin("Scene Outliner", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);
	ImGui::PopStyleVar();

	m_widthPixels = ImGui::GetWindowWidth();
}

void SceneOutlinerPanel::BuildSceneTable() noexcept
{
	const EditorSceneModel& model = m_scene.GetModel();
	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();
	ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(4.0f, 2.0f));
	constexpr ImGuiTableFlags tableFlags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoPadOuterX;
	if (ImGui::BeginTable("##OutlinerTable", 3, tableFlags, ImGui::GetContentRegionAvail()))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 20.0f);
		ImGui::TableSetupColumn("Item Label", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 88.0f);
		ImGui::TableHeadersRow();

		DrawEntrySection(SceneOutlinerFilter::Cameras, "Camera", "Camera", "No cameras", model.GetCameras());
		DrawEntrySection(SceneOutlinerFilter::All, "Sky", "Sky", "", std::span(&model.GetSkyEnvironment(), 1));
		DrawEntrySection(SceneOutlinerFilter::Lights, "Lights", "Lights", "No lights", model.GetLights());
		DrawEntrySection(SceneOutlinerFilter::Meshes, "Meshes", "Meshes", "No meshes", model.GetMeshes());
		ImGui::EndTable();
	}
	ImGui::PopStyleVar();
}

void SceneOutlinerPanel::BuildUI(float topInsetPixels, bool bDisableInteraction)
{
	BeginWindow(topInsetPixels);
	DrawOutlinerHeader();

	if (!m_scene.GetModel().HasWorld())
	{
		ImGui::TextDisabled("Scene outliner unavailable");
		ImGui::End();
		return;
	}

	ImGui::BeginDisabled(bDisableInteraction);
	BuildToolbar();
	BuildSceneTable();
	ImGui::EndDisabled();

	ImGui::End();
}
