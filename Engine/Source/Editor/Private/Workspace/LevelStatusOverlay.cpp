// Tells the user that a level is loading or why the last load failed.

#include "Workspace/EditorUiImplementation.h"

#include "GameFramework/Public/Level/LevelSession.h"

#include <imgui.h>

#include <algorithm>
#include <string_view>

void EditorUiImplementation::DrawLevelStatus(bool bLoading) noexcept
{
	const std::string_view diagnostic = m_levelSession.GetLastLoadDiagnostic();
	if (!bLoading && diagnostic.empty())
	{
		return;
	}

	const ImGuiViewport& viewport = *ImGui::GetMainViewport();
	const float width = (std::min)(560.0f * ImGui::GetStyle().FontScaleDpi, viewport.WorkSize.x);
	ImGui::SetNextWindowPos(viewport.GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(width, 0.0f));
	const char* title = bLoading ? "Loading level##LevelLoading" : "Level operation##LevelFailure";
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoFocusOnAppearing;
	if (ImGui::Begin(title, nullptr, flags) && !diagnostic.empty())
	{
		ImGui::TextWrapped("%.*s", static_cast<int>(diagnostic.size()), diagnostic.data());
	}
	ImGui::End();
}
