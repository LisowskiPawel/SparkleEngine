// Begins a side panel docked to its screen edge and keeps the panel's width within the display.

#include "EditorWorkspaceLayout.h"

#include <algorithm>
#include <imgui.h>

void EditorWorkspaceLayout::BeginScenePanel(const char* title, ScenePanelSide side, float topInsetPixels, float& widthPixels) noexcept
{
	const ImVec2 display = ImGui::GetIO().DisplaySize;
	const bool bLeft = side == ScenePanelSide::Left;
	const float minWidth = bLeft ? 220.0f : 320.0f;
	const float maxFraction = bLeft ? 0.5f : 0.7f;
	const float maxWidth = (std::max)(minWidth + 1.0f, display.x * maxFraction);
	widthPixels = std::clamp(widthPixels, minWidth, maxWidth);
	const float height = (std::max)(1.0f, display.y - topInsetPixels);
	const float x = bLeft ? 0.0f : display.x - widthPixels;

	ImGui::SetNextWindowPos(ImVec2(x, topInsetPixels), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(widthPixels, height), ImGuiCond_Once);
	ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, height), ImVec2(maxWidth, height));
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings;
	ImGui::Begin(title, nullptr, flags);
	widthPixels = ImGui::GetWindowWidth();
}
