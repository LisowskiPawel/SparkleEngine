#include "PCH.h"
#include "Workspace/UIImplementation.h"

#include "Level/LevelSession.h"
#include "Window/Window.h"

#include <imgui.h>

#include <algorithm>
#include <string_view>

static void PositionLevelStatus() noexcept
{
	const ImGuiViewport& viewport = *ImGui::GetMainViewport();
	const ImVec2 center(viewport.WorkPos.x + viewport.WorkSize.x * 0.5f, viewport.WorkPos.y + viewport.WorkSize.y * 0.5f);
	const float preferredWidth = 560.0f * ImGui::GetStyle().FontScaleDpi;
	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2((std::min) (preferredWidth, viewport.WorkSize.x), 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), viewport.WorkSize);
}

void UI::Implementation::DrawLevelStatus(bool bLoading) noexcept
{
	const std::string_view diagnostic = m_levelSession ? m_levelSession->GetLastLoadDiagnostic() : std::string_view{};
	if (!bLoading && diagnostic.empty())
	{
		return;
	}

	PositionLevelStatus();
	const char* title = bLoading ? "Loading level##LevelLoading" : "Level operation##LevelFailure";
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
	    | ImGuiWindowFlags_NoFocusOnAppearing;
	if (ImGui::Begin(title, nullptr, flags))
	{
		if (!bLoading && ImGui::IsWindowAppearing())
		{
			ImGui::SetWindowFocus();
		}
		if (!diagnostic.empty())
		{
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextUnformatted(diagnostic.data(), diagnostic.data() + diagnostic.size());
			ImGui::PopTextWrapPos();
		}
		if (ImGui::Button("Quit Editor"))
		{
			m_window.RequestClose();
		}
	}
	ImGui::End();
}
