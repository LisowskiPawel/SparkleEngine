// The settings window: where the user changes saved engine settings and learns when one needs a restart.

#include "Settings/SettingsPanel.h"

#include "Core/Public/Console/ConsoleVariable.h"
#include "Icons/EditorGlyphs.h"
#include "Settings/ConsoleVariableWidgets.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <utility>

static constexpr const char* AdapterPreferenceVariable = "r.Rhi.Device.PreferHighPerformanceAdapter";

static ConsoleVariableControlRequest MakeDefaultsRequest()
{
	ConsoleVariableControlRequest request{.Operation = ConsoleVariableControlOperation::Set};
	for (const ConsoleVariableBase* variable : ConsoleVariableBase::GetRegistered())
	{
		const bool bIsUserSetting = variable->GetScope() == ConsoleVariableScope::UserSetting;
		if (bIsUserSetting)
		{
			const auto name = variable->GetName();
			request.Entries.push_back({std::string(name), variable->GetDefaultValueAsString()});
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
	const bool bEntriesEmpty = edits.Entries.empty();
	if (!bEntriesEmpty)
	{
		m_editError = m_variables(std::move(edits)).Error;
	}
}

void SettingsPanel::DrawControls()
{
	const bool bEditErrorEmpty = m_editError.empty();
	if (!bEditErrorEmpty)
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
	const auto workCenter = viewport->GetWorkCenter();
	ImGui::SetNextWindowPos(workCenter, ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(700.0f * dpiScale, 640.0f * dpiScale), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(minimumSize, viewport->WorkSize);
	static const std::string settingsTitle = EditorGlyphs::Label(EditorGlyphs::Settings, "Settings###EditorSettings");
	const bool bWindowVisible = ImGui::Begin(settingsTitle.c_str(), &m_bIsOpen);
	if (bWindowVisible)
	{
		static const std::string resetLabel = EditorGlyphs::Label(EditorGlyphs::Reset, "Reset rendering defaults");
		const bool bButtonPressed = ImGui::Button(resetLabel.c_str());
		if (bButtonPressed)
		{
			auto resetRequest = MakeDefaultsRequest();
			Submit(std::move(resetRequest));
		}

		static const std::string searchHint = EditorGlyphs::Label(EditorGlyphs::Search, "Find rendering settings");
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputTextWithHint("##SettingsSearch", searchHint.c_str(), &m_sectionFilter);
		ImGui::Separator();

		const bool bPendingRestart = m_bSessionPreferHighPerformanceAdapter != ReadConsoleVariableBool(AdapterPreferenceVariable);
		const float footerHeight = bPendingRestart ? ImGui::GetFrameHeightWithSpacing() : 0.0f;
		const bool bSettingsContentOpen = ImGui::BeginChild("SettingsContent", ImVec2(0.0f, -footerHeight));
		if (bSettingsContentOpen)
		{
			DrawControls();
		}

		ImGui::EndChild();

		const bool bRestartRequested = bPendingRestart && ImGui::Button("Restart to apply");
		if (bRestartRequested)
		{
			m_restartHandler();
		}
	}

	ImGui::End();
}
