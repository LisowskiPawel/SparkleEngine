#include "Console/EditorConsolePanel.h"
#include "Icons/EditorGlyphs.h"

#include "Editor/Public/Console/ConsoleOutput.h"
#include "Console/ConsoleSession.h"

#include <imgui.h>

#include <algorithm>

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
	m_bIsOpen = !m_bIsOpen;
	m_bFocusInput = m_bIsOpen;
}

float EditorConsolePanel::GetDockHeight(float availableHeight) const noexcept
{
	const float preferred = 280.0f * ImGui::GetStyle().FontScaleDpi;
	return m_bIsOpen ? (std::min)(preferred, availableHeight * 0.45f) : 0.0f;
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
	if (ImGui::Begin(EditorGlyphs::Label(EditorGlyphs::Console, "Console###Console").c_str(), &m_bIsOpen, flags))
	{
		ImGui::BeginDisabled(bDisableInteraction);
		if (ImGui::SmallButton(EditorGlyphs::Label(EditorGlyphs::Clear, "Clear output").c_str()))
		{
			m_session.ClearOutput();
		}
		ImGui::EndDisabled();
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
	const std::string_view line(data.Buf, static_cast<std::size_t>(data.BufTextLen));
	if (const auto replacement = session.GetHistory().Navigate(data.EventKey == ImGuiKey_UpArrow, line))
	{
		data.DeleteChars(0, data.BufTextLen);
		data.InsertChars(0, replacement->data(), replacement->data() + replacement->size());
	}
	return 0;
}

void EditorConsolePanel::DrawScrollback()
{
	m_outputTextBuffer.clear();
	for (const ConsoleOutputRecord& record : m_session.GetOutputRecords())
	{
		m_outputTextBuffer += record.Text + '\n';
	}
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoUndoRedo;
	const ImVec2 available = ImGui::GetContentRegionAvail();
	const float scrollbackHeight = (std::max)(32.0f, available.y - ImGui::GetFrameHeightWithSpacing());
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
		m_session.SubmitLine(m_inputBuffer.data());
		m_inputBuffer[0] = '\0';
		m_bFocusInput = true;
	}
	ImGui::EndDisabled();
}
