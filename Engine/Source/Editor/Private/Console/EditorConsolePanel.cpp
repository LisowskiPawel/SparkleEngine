// The editor console: where the user types commands and reads what the engine reported.

#include "Console/EditorConsolePanel.h"
#include "Icons/EditorGlyphs.h"

#include "Core/Public/Strings/StringUtils.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>

EditorConsolePanel::EditorConsolePanel(ConsoleCommandActions actions) :
	m_actions(std::move(actions))
{
}

void EditorConsolePanel::CompileShaders(bool bGenerateSymbols)
{
	ConsoleOutputRecord result = m_actions.RequestShaderCompile(bGenerateSymbols);
	Append(std::move(result));
	RequestFocus();
}

void EditorConsolePanel::Append(ConsoleOutputRecord record)
{
	if (record.Text.empty())
	{
		return;
	}
	m_scrollback.append(record.Text).push_back('\n');
	constexpr std::size_t maximumBytes = 256 * 1024;
	if (m_scrollback.size() > maximumBytes)
	{
		const std::size_t firstRetainedLine = m_scrollback.find('\n', m_scrollback.size() - maximumBytes);
		m_scrollback.erase(0, firstRetainedLine + 1);
	}
}

void EditorConsolePanel::SubmitLine(std::string_view line)
{
	line = Strings::TrimAsciiWhitespace(line);
	if (line.empty())
	{
		return;
	}
	const bool bRepeated = !m_history.empty() && m_history.back() == line;
	if (!bRepeated)
	{
		m_history.emplace_back(line);
		constexpr std::size_t maximumHistoryEntries = 128;
		if (m_history.size() > maximumHistoryEntries)
		{
			m_history.pop_front();
		}
	}
	m_historyPosition = m_history.size();
	Append(ConsoleOutputRecord::Success("> " + std::string(line)));
	ConsoleOutputRecord result = ExecuteConsoleLine(m_actions, line);
	Append(std::move(result));
}

std::optional<std::string_view> EditorConsolePanel::NavigateHistory(bool bPrevious, std::string_view currentLine)
{
	const std::size_t end = m_history.size();
	if (bPrevious && m_historyPosition > 0)
	{
		if (m_historyPosition == end)
		{
			m_pendingLine = currentLine;
		}
		return m_history[--m_historyPosition];
	}
	if (!bPrevious && m_historyPosition < end)
	{
		++m_historyPosition;
		return m_historyPosition == end ? m_pendingLine : m_history[m_historyPosition];
	}
	return std::nullopt;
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
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
	if (ImGui::Begin(EditorGlyphs::Label(EditorGlyphs::Console, "Console###Console").c_str(), &m_bIsOpen, flags))
	{
		ImGui::BeginDisabled(bDisableInteraction);
		if (ImGui::SmallButton(EditorGlyphs::Label(EditorGlyphs::Clear, "Clear output").c_str()))
		{
			m_scrollback.clear();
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

int EditorConsolePanel::HandleInput(ImGuiInputTextCallbackData* callbackData)
{
	ImGuiInputTextCallbackData& data = *callbackData;
	if (data.EventFlag == ImGuiInputTextFlags_CallbackCharFilter)
	{
		// The keystroke that opens the console can deliver its character after the input gains focus.
		return data.EventChar == '`' || data.EventChar == '~';
	}
	auto& console = *static_cast<EditorConsolePanel*>(data.UserData);
	const std::string_view line(data.Buf, static_cast<std::size_t>(data.BufTextLen));
	const std::optional<std::string_view> replacement = console.NavigateHistory(data.EventKey == ImGuiKey_UpArrow, line);
	if (replacement)
	{
		data.DeleteChars(0, data.BufTextLen);
		data.InsertChars(0, replacement->data(), replacement->data() + replacement->size());
	}
	return 0;
}

void EditorConsolePanel::DrawScrollback()
{
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoUndoRedo;
	const ImVec2 available = ImGui::GetContentRegionAvail();
	const float scrollbackHeight = (std::max)(32.0f, available.y - ImGui::GetFrameHeightWithSpacing());
	const ImVec2 scrollbackSize(available.x, scrollbackHeight);
	ImGui::InputTextMultiline("##EditorConsoleScrollback", m_scrollback.data(), m_scrollback.size() + 1, scrollbackSize, flags);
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
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCharFilter;
	if (ImGui::InputTextWithHint("##EditorConsoleCommandInput", "Enter command", &m_input, flags, &HandleInput, this))
	{
		SubmitLine(m_input);
		m_input.clear();
		m_bFocusInput = true;
	}
	ImGui::EndDisabled();
}
