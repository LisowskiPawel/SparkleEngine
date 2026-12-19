#include "Settings/SettingsPanel.h"

#include "Settings/Rendering/RenderingSettingsPanel.h"
#include "Settings/EngineRenderingSettingsController.h"
#include "Icons/EditorIcon.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <cfloat>
#include <string>
#include <utility>

SettingsPanel::SettingsPanel(EngineRenderingSettingsController& renderingSettings, std::function<void()> requestRestart) :
    m_renderingSettings(renderingSettings),
    m_restartHandler(std::move(requestRestart))
{
}

void SettingsPanel::Open() noexcept
{
	if (!m_bIsOpen)
	{
		m_renderingSettings.RefreshFromRuntimeState();
		m_bIsOpen = true;
	}
}

void SettingsPanel::BuildUI(bool bDisableInteraction)
{
	if (!m_bIsOpen)
	{
		return;
	}

	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	const ImVec2 minimumSize((std::min) (480.0f * dpiScale, viewport->WorkSize.x), 0.0f);
	ImGui::SetNextWindowPos(viewport->GetWorkCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(700.0f * dpiScale, 640.0f * dpiScale), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(minimumSize, viewport->WorkSize);
	const std::string title = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Settings, "Settings") + "###EditorSettings";
	if (ImGui::Begin(title.c_str(), &m_bIsOpen))
	{
		DrawToolbar(bDisableInteraction);
		const bool bPendingRestart = m_renderingSettings.HasPendingRestart();
		const float footerHeight = bPendingRestart ? ImGui::GetFrameHeightWithSpacing() : 0.0f;
		if (ImGui::BeginChild("SettingsContent", ImVec2(0.0f, -footerHeight)))
		{
			DrawRenderingSettings(m_renderingSettings, bDisableInteraction, m_filterText.c_str());
		}
		ImGui::EndChild();

		if (bPendingRestart)
		{
			ImGui::BeginDisabled(!m_restartHandler || bDisableInteraction);
			if (ImGui::Button("Restart to apply"))
			{
				m_restartHandler();
			}
			ImGui::EndDisabled();
		}
	}
	ImGui::End();
}

void SettingsPanel::DrawToolbar(bool bDisableInteraction)
{
	ImGui::BeginDisabled(bDisableInteraction);
	const std::string resetLabel = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Reset, "Reset rendering defaults");
	if (ImGui::Button(resetLabel.c_str()))
	{
		m_renderingSettings.ResetDefaults();
	}
	ImGui::EndDisabled();

	ImGui::SetNextItemWidth(-FLT_MIN);
	const std::string searchHint = EditorIcons::MakeIconLabel(EditorIcons::EditorIcon::Search, "Search");
	ImGui::InputTextWithHint("##SettingsSearch", searchHint.c_str(), &m_filterText);
}
