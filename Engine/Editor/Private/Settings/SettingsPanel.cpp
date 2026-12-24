#include "Settings/SettingsPanel.h"
#include "Icons/EditorGlyphs.h"

#include "Settings/Rendering/RenderingSettingsPanel.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <exception>
#include <utility>

SettingsPanel::SettingsPanel(CommitHandler commit, CaptureHandler capture, std::function<void()> requestRestart) :
    m_state(capture ? capture() : EngineRenderingSettingsState{}),
    m_bSessionPreferHighPerformanceAdapter(m_state.bPreferHighPerformanceAdapter),
    m_commit(std::move(commit)),
    m_capture(std::move(capture)),
    m_restartHandler(std::move(requestRestart))
{
}

void SettingsPanel::Open() noexcept
{
	if (!m_bIsOpen && m_capture)
	{
		m_state = m_capture();
	}
	m_bIsOpen = true;
}

void SettingsPanel::Commit(EngineRenderingSettingsState draft)
{
	if (!m_commit)
	{
		m_saveError = "Settings persistence is unavailable.";
		return;
	}
	try
	{
		m_commit(draft);
		m_state = draft;
		m_saveError.clear();
	}
	catch (const std::exception& error)
	{
		m_saveError = error.what();
	}
}

void SettingsPanel::DrawControls(bool bDisableInteraction)
{
	if (!m_saveError.empty())
	{
		ImGui::TextWrapped("Settings were not saved: %s", m_saveError.c_str());
		ImGui::Dummy(ImVec2(0.0f, 4.0f));
	}
	ImGui::BeginDisabled(bDisableInteraction);
	auto draft = m_state;
	const bool bEdited = DrawRenderingSettings(draft, m_sectionFilter);
	ImGui::EndDisabled();
	if (bEdited)
	{
		Commit(draft);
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
	if (ImGui::Begin(EditorGlyphs::Label(EditorGlyphs::Settings, "Settings###EditorSettings").c_str(), &m_bIsOpen))
	{
		ImGui::BeginDisabled(bDisableInteraction);
		if (ImGui::Button(EditorGlyphs::Label(EditorGlyphs::Reset, "Reset rendering defaults").c_str()))
		{
			Commit({});
		}
		ImGui::EndDisabled();

		static const std::string searchHint = EditorGlyphs::Label(EditorGlyphs::Search, "Find rendering settings");
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputTextWithHint("##SettingsSearch", searchHint.c_str(), &m_sectionFilter);
		ImGui::Separator();

		const bool bPendingRestart = m_bSessionPreferHighPerformanceAdapter != m_state.bPreferHighPerformanceAdapter;
		const float footerHeight = bPendingRestart ? ImGui::GetFrameHeightWithSpacing() : 0.0f;
		if (ImGui::BeginChild("SettingsContent", ImVec2(0.0f, -footerHeight)))
		{
			DrawControls(bDisableInteraction);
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
