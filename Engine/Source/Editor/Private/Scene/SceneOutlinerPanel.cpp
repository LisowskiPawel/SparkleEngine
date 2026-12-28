// The scene outliner: lets the user find, select and hide the objects of the open level.

#include "Scene/SceneOutlinerPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Icons/EditorGlyphs.h"
#include "Scene/EditorSceneSession.h"

#include <cfloat>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

SceneOutlinerPanel::SceneOutlinerPanel(EditorSceneSession& scene) noexcept :
	m_scene(scene)
{
}

void SceneOutlinerPanel::DrawSearch()
{
	ImGui::SetNextItemWidth(-FLT_MIN);
	static const std::string searchHint = EditorGlyphs::Label(EditorGlyphs::Search, "Search scene");
	ImGui::InputTextWithHint("##SceneSearch", searchHint.c_str(), &m_searchText);
}

static bool BeginSection(const char* label)
{
	const std::string heading = EditorGlyphs::Label(EditorGlyphs::FolderOpen, label);
	return ImGui::CollapsingHeader(heading.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
}

void SceneOutlinerPanel::DrawEntry(const SceneObjectPresentation::Entry& entry)
{
	const bool bLabelMatches = Strings::ContainsIgnoreCase(entry.Label, m_searchText);
	const bool bMatchesSearch = bLabelMatches || Strings::ContainsIgnoreCase(entry.TypeLabel, m_searchText);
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

void SceneOutlinerPanel::DrawSceneRows()
{
	const WorldReadView& world = m_scene.GetWorld();
	const auto drawEntries = [this](const auto& objects)
	{
		for (std::size_t index = 0; index < objects.size(); ++index)
		{
			const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(objects[index], index);
			DrawEntry(entry);
		}
	};
	if (ImGui::BeginChild("Objects"))
	{
		if (BeginSection("Cameras"))
		{
			drawEntries(world.GetCameras());
		}
		if (BeginSection("Sky"))
		{
			const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment());
			DrawEntry(entry);
		}
		if (BeginSection("Lights"))
		{
			drawEntries(world.GetLights());
		}
		if (BeginSection("Meshes"))
		{
			drawEntries(world.GetMeshes());
		}
	}
	ImGui::EndChild();
}

void SceneOutlinerPanel::Draw()
{
	ImGui::SeparatorText("Scene Outliner");
	if (!m_scene.GetWorld().IsValid())
	{
		ImGui::TextDisabled("Scene outliner unavailable");
		return;
	}

	DrawSearch();
	DrawSceneRows();
}
