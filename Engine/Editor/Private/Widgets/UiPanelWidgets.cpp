#include "PCH.h"
#include "Widgets/UiPanelWidgets.h"

#include "Style/SparkleUiPalette.h"

#include <imgui.h>

namespace EditorWidgets
{
	bool DrawFilterChip(const char* label, bool bActive) noexcept
	{
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5.0f, 2.0f));
		ImGui::PushStyleColor(ImGuiCol_Button, bActive ? SparkleUiPalette::ButtonBackgroundActive() : SparkleUiPalette::ButtonBackground());
		ImGui::PushStyleColor(ImGuiCol_Text, bActive ? SparkleUiPalette::TextPrimary() : SparkleUiPalette::TextMuted());

		ImGui::PushID("FilterChip");
		const bool bPressed = ImGui::SmallButton(label);
		ImGui::PopID();
		ImGui::PopStyleColor(2);
		ImGui::PopStyleVar();
		return bPressed;
	}
}
