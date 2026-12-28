// The settings window: where the user changes saved engine settings and learns when one needs a restart.

#include "Settings/SettingsPanel.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Icons/EditorGlyphs.h"
#include "Settings/ConsoleVariableWidgets.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <utility>

static constexpr const char* AdapterPreferenceVariable = "r.PreferHighPerformanceAdapter";

static ConsoleVariableControlRequest MakeDefaultsRequest()
{
	ConsoleVariableControlRequest request{.Operation = ConsoleVariableControlOperation::Set};
	for (const ConsoleVariableBase* variable : ConsoleVariableBase::GetRegistered())
	{
		if (variable->GetScope() == ConsoleVariableScope::UserSetting)
		{
			request.Entries.push_back({std::string(variable->GetName()), variable->GetDefaultValueAsString()});
		}
	}
	return request;
}

SettingsPanel::SettingsPanel(const ConsoleVariableControlExecutor& variables, std::function<void()> requestRestart) :
	m_variables(variables),
	m_bSessionPreferHighPerformanceAdapter(ReadConsoleVariableBool(AdapterPreferenceVariable)),
	m_restartHandler(std::move(requestRestart))
{
}

void SettingsPanel::Submit(ConsoleVariableControlRequest edits)
{
	if (!edits.Entries.empty())
	{
		m_editError = m_variables(std::move(edits)).Error;
	}
}

void SettingsPanel::DrawControls()
{
	if (!m_editError.empty())
	{
		ImGui::TextWrapped("%s", m_editError.c_str());
		ImGui::Dummy(ImVec2(0.0f, 4.0f));
	}

	ConsoleVariableControlRequest edits{.Operation = ConsoleVariableControlOperation::Set};
	DrawRenderingSettings(edits);
	Submit(std::move(edits));
}

void SettingsPanel::Draw()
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
		if (ImGui::Button(EditorGlyphs::Label(EditorGlyphs::Reset, "Reset rendering defaults").c_str()))
		{
			Submit(MakeDefaultsRequest());
		}

		static const std::string searchHint = EditorGlyphs::Label(EditorGlyphs::Search, "Find rendering settings");
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputTextWithHint("##SettingsSearch", searchHint.c_str(), &m_sectionFilter);
		ImGui::Separator();

		const bool bPendingRestart = m_bSessionPreferHighPerformanceAdapter != ReadConsoleVariableBool(AdapterPreferenceVariable);
		const float footerHeight = bPendingRestart ? ImGui::GetFrameHeightWithSpacing() : 0.0f;
		if (ImGui::BeginChild("SettingsContent", ImVec2(0.0f, -footerHeight)))
		{
			DrawControls();
		}
		ImGui::EndChild();

		if (bPendingRestart && ImGui::Button("Restart to apply"))
		{
			m_restartHandler();
		}
	}
	ImGui::End();
}
