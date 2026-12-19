#include "Console/EditorConsolePanel.h"

#include "Editor/Public/Console/ConsoleOutput.h"
#include "Console/ConsoleSession.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Icons/EditorIcon.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <optional>

EditorConsolePanel::EditorConsolePanel(ConsoleSession& session) noexcept :
    m_session(session)
{
}

void EditorConsolePanel::RequestFocus() noexcept
{
	m_bIsOpen = true;
	m_bFocusInput = true;
}

void EditorConsolePanel::ToggleOpen() noexcept
{
	if (m_bIsOpen)
	{
		m_bIsOpen = false;
	}
	else
	{
		RequestFocus();
	}
}

float EditorConsolePanel::GetDockHeight(float availableHeight) const noexcept
{
	const float preferred = 280.0f * ImGui::GetStyle().FontScaleDpi;
	return m_bIsOpen ? (std::min) (preferred, availableHeight * 0.45f) : 0.0f;
}

void EditorConsolePanel::BuildUI(ImVec2 position, ImVec2 size, bool bDisableInteraction)
{
	if (!m_bIsOpen || size.y <= 0.0f)
	{
		return;
	}

	ImGui::SetNextWindowPos(position);
	ImGui::SetNextWindowSize(size);
	constexpr auto flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
	if (ImGui::Begin("Console", &m_bIsOpen, flags))
	{
		DrawToolbar(bDisableInteraction);
		DrawScrollback();
		DrawInputLine(bDisableInteraction);

		const bool bFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
		const bool bClose = bFocused && ImGui::IsKeyPressed(ImGuiKey_Escape);
		if (bClose && !bDisableInteraction)
		{
			m_bIsOpen = false;
		}
	}
	ImGui::End();
}

int EditorConsolePanel::HandleInputHistory(ImGuiInputTextCallbackData* callbackData)
{
	ImGuiInputTextCallbackData& data = *callbackData;
	ConsoleSession& session = static_cast<EditorConsolePanel*>(data.UserData)->m_session;
	std::optional<std::string> replacement;
	if (data.EventKey == ImGuiKey_UpArrow)
	{
		const std::string_view currentLine(data.Buf, static_cast<std::size_t>(data.BufTextLen));
		replacement = session.GetHistory().NavigatePrevious(currentLine);
	}
	else if (data.EventKey == ImGuiKey_DownArrow)
	{
		replacement = session.GetHistory().NavigateNext();
	}

	if (replacement)
	{
		data.DeleteChars(0, data.BufTextLen);
		data.InsertChars(0, replacement->c_str());
	}
	return 0;
}

void EditorConsolePanel::SubmitInput()
{
	const std::string_view input(m_inputBuffer.data());
	m_session.SubmitLine(input);
	m_inputBuffer[0] = '\0';
	m_bFocusInput = true;
}

void EditorConsolePanel::DrawToolbar(bool bDisableInteraction)
{
	ImGui::BeginDisabled(bDisableInteraction);
	using EditorIcons::EditorIcon;
	if (ImGui::Button(EditorIcons::MakeIconLabel(EditorIcon::Help, "Help").c_str()))
	{
		m_session.SubmitLine("Help");
	}
	ImGui::SameLine();
	if (ImGui::Button(EditorIcons::MakeIconLabel(EditorIcon::Clear, "Clear").c_str()))
	{
		m_session.ClearOutput();
	}
	ImGui::SameLine();
	if (ImGui::Button(EditorIcons::MakeIconLabel(EditorIcon::Copy, "Copy").c_str()))
	{
		BuildOutputTextBuffer();
		ImGui::SetClipboardText(m_outputTextBuffer.c_str());
	}
	ImGui::SameLine();
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::InputTextWithHint("##EditorConsoleFilter", "Filter output", m_filterBuffer.data(), m_filterBuffer.size());
	ImGui::EndDisabled();
}

void EditorConsolePanel::DrawScrollback()
{
	BuildOutputTextBuffer();
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoUndoRedo;
	const ImVec2 available = ImGui::GetContentRegionAvail();
	const float scrollbackHeight = (std::max) (32.0f, available.y - ImGui::GetFrameHeightWithSpacing());
	const ImVec2 scrollbackSize(available.x, scrollbackHeight);
	ImGui::InputTextMultiline("##EditorConsoleScrollback", m_outputTextBuffer.data(), m_outputTextBuffer.size(), scrollbackSize, flags);
}

void EditorConsolePanel::DrawInputLine(bool bDisableInteraction)
{
	ImGui::BeginDisabled(bDisableInteraction);
	if (m_bFocusInput)
	{
		ImGui::SetKeyboardFocusHere();
		m_bFocusInput = false;
	}

	ImGui::SetNextItemWidth(-1.0f);
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackHistory;
	const bool bConsoleCommandSubmitted = ImGui::InputTextWithHint("##EditorConsoleCommandInput", "Enter command", m_inputBuffer.data(), m_inputBuffer.size(), flags, &HandleInputHistory, this);

	if (bConsoleCommandSubmitted)
	{
		SubmitInput();
	}
	ImGui::EndDisabled();
}

void EditorConsolePanel::BuildOutputTextBuffer()
{
	const std::string_view filter(m_filterBuffer.data());
	m_outputTextBuffer.clear();
	for (const ConsoleOutputRecord& record : m_session.GetOutputRecords())
	{
		if (!filter.empty() && !Strings::ContainsIgnoreCase(record.Text, filter))
		{
			continue;
		}

		m_outputTextBuffer += record.Text;
		m_outputTextBuffer += '\n';
	}

	m_outputTextBuffer.push_back('\0');
}
