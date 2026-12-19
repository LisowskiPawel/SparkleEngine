#include "Workspace/TitleBarWindowControls.h"

#include "Window/Window.h"

#include <imgui.h>
#include <algorithm>

void DrawTitleBarWindowControls(Window& window) noexcept
{
	if (window.IsFullScreen())
	{
		return;
	}

	const float buttonHeight = ImGui::GetFrameHeight();
	const float buttonWidth = buttonHeight * 1.35f;
	const float gap = ImGui::GetStyle().ItemSpacing.x;
	const float controlsWidth = 3.0f * (buttonWidth + gap);
	ImGui::SameLine();
	const float dragRegionWidth = (std::max) (1.0f, ImGui::GetContentRegionAvail().x - controlsWidth);

	const ImVec2 dragStart = ImGui::GetCursorScreenPos();
	window.SetTitleBarDragRegion(dragStart.x, dragStart.y, dragStart.x + dragRegionWidth, dragStart.y + buttonHeight);
	ImGui::Dummy(ImVec2(dragRegionWidth, buttonHeight));

	const ImVec2 buttonSize(buttonWidth, buttonHeight);
	ImGui::SameLine();
	if (ImGui::Button("\xe2\x88\x92##Minimize", buttonSize))
	{
		window.Minimize();
	}
	ImGui::SetItemTooltip("Minimize");

	ImGui::SameLine();
	const bool bMaximized = window.IsMaximized();
	const char* maximizeLabel = bMaximized ? "\xe2\x9d\x90###Maximize" : "\xe2\x96\xa1###Maximize";
	if (ImGui::Button(maximizeLabel, buttonSize))
	{
		window.ToggleMaximizeRestore();
	}
	ImGui::SetItemTooltip("%s", bMaximized ? "Restore" : "Maximize");

	ImGui::SameLine();
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.68f, 0.19f, 0.22f, 1.0f));
	const bool bClose = ImGui::Button("\xc3\x97##Close", buttonSize);
	ImGui::PopStyleColor();
	if (bClose)
	{
		window.RequestClose();
	}
	ImGui::SetItemTooltip("Close");
}
