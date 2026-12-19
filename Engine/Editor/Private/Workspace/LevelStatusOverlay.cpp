#include "Workspace/UIImplementation.h"

#include "Level/LevelSession.h"
#include "Window/Window.h"

#include <imgui.h>

#include <algorithm>
#include <string_view>

void UI::Implementation::DrawLevelStatus(bool bLoading) noexcept
{
	const std::string_view diagnostic = m_levelSession ? m_levelSession->GetLastLoadDiagnostic() : std::string_view{};
	if (!bLoading && diagnostic.empty())
	{
		return;
	}

	const ImGuiViewport& viewport = *ImGui::GetMainViewport();
	const float width = (std::min) (560.0f * ImGui::GetStyle().FontScaleDpi, viewport.WorkSize.x);
	ImGui::SetNextWindowPos(viewport.GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(width, 0.0f));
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
