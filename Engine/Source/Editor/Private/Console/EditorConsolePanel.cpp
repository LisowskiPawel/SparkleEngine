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
	const bool bTextEmpty = record.Text.empty();
	if (bTextEmpty)
	{
		return;
	}

	m_scrollback.append(record.Text).push_back('\n');
	constexpr std::size_t maximumBytes = 256 * 1024;
	const bool bScrollbackSizeAboveLimit = m_scrollback.size() > maximumBytes;
	if (bScrollbackSizeAboveLimit)
	{
		const std::size_t firstRetainedLine = m_scrollback.find('\n', m_scrollback.size() - maximumBytes);
		m_scrollback.erase(0, firstRetainedLine + 1);
	}
}

void EditorConsolePanel::SubmitLine(std::string_view line)
{
	line = Strings::TrimAsciiWhitespace(line);
	const bool bLineEmpty = line.empty();
	if (bLineEmpty)
	{
		return;
	}

	const bool bRepeated = !m_history.empty() && m_history.back() == line;
	if (!bRepeated)
	{
		m_history.emplace_back(line);
		constexpr std::size_t maximumHistoryEntries = 128;
		const bool bHistorySizeAboveLimit = m_history.size() > maximumHistoryEntries;
		if (bHistorySizeAboveLimit)
		{
			m_history.pop_front();
		}
	}

	m_historyPosition = m_history.size();
	auto echo = ConsoleOutputRecord::Success("> " + std::string(line));
	Append(std::move(echo));
	ConsoleOutputRecord result = ExecuteConsoleLine(m_actions, line);
	Append(std::move(result));
}

std::optional<std::string_view> EditorConsolePanel::NavigateHistory(bool bPrevious, std::string_view currentLine)
{
	const std::size_t end = m_history.size();
	const bool bMoveBack = bPrevious && m_historyPosition > 0;
	if (bMoveBack)
	{
		const bool bAtHistoryEnd = m_historyPosition == end;
		if (bAtHistoryEnd)
		{
			m_pendingLine = currentLine;
		}

		--m_historyPosition;
		return m_history[m_historyPosition];
	}

	const bool bMoveForward = !bPrevious && m_historyPosition < end;
	if (bMoveForward)
	{
		++m_historyPosition;
		const std::string_view historyLine = m_historyPosition == end ? m_pendingLine : m_history[m_historyPosition];
		return historyLine;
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
	const auto dockHeight = m_bIsOpen ? (std::min) (preferred, availableHeight * 0.45f) : 0.0f;
	return dockHeight;
}

void EditorConsolePanel::Draw(ImVec2 position, ImVec2 size)
{
	const bool bSkipConsole = !m_bIsOpen || size.y <= 0.0f;
	if (bSkipConsole)
	{
		return;
	}

	ImGui::SetNextWindowPos(position);
	ImGui::SetNextWindowSize(size);
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
	static const std::string consoleTitle = EditorGlyphs::Label(EditorGlyphs::Console, "Console###Console");
	const bool bWindowVisible = ImGui::Begin(consoleTitle.c_str(), &m_bIsOpen, flags);
	if (bWindowVisible)
	{
		static const std::string clearLabel = EditorGlyphs::Label(EditorGlyphs::Clear, "Clear output");
		const bool bButtonPressed = ImGui::SmallButton(clearLabel.c_str());
		if (bButtonPressed)
		{
			m_scrollback.clear();
		}

		DrawScrollback();
		DrawInputLine();

		const bool bFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
		const bool bDismissRequested = bFocused && ImGui::IsKeyPressed(ImGuiKey_Escape);
		if (bDismissRequested)
		{
			m_bIsOpen = false;
		}
	}

	ImGui::End();
}

int EditorConsolePanel::HandleInput(ImGuiInputTextCallbackData* callbackData)
{
	ImGuiInputTextCallbackData& data = *callbackData;
	const bool bEventFlagMatches = data.EventFlag == ImGuiInputTextFlags_CallbackCharFilter;
	if (bEventFlagMatches)
	{
		// The keystroke that opens the console can deliver its character after the input gains focus.
		const auto handleInput = data.EventChar == '`' || data.EventChar == '~';
		return handleInput;
	}

	auto& console = *static_cast<EditorConsolePanel*>(data.UserData);
	const std::string_view line(data.Buf, static_cast<std::size_t>(data.BufTextLen));
	const std::optional<std::string_view> replacement = console.NavigateHistory(data.EventKey == ImGuiKey_UpArrow, line);
	const bool bHasReplacement = static_cast<bool>(replacement);
	if (bHasReplacement)
	{
		data.DeleteChars(0, data.BufTextLen);
		auto* const replacementData = replacement->data();
		data.InsertChars(0, replacementData, replacement->data() + replacement->size());
	}

	return 0;
}

void EditorConsolePanel::DrawScrollback()
{
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoUndoRedo;
	const ImVec2 available = ImGui::GetContentRegionAvail();
	const float scrollbackHeight = (std::max) (32.0f, available.y - ImGui::GetFrameHeightWithSpacing());
	const ImVec2 scrollbackSize(available.x, scrollbackHeight);
	auto* const scrollbackData = m_scrollback.data();
	ImGui::InputTextMultiline("##EditorConsoleScrollback", scrollbackData, m_scrollback.size() + 1, scrollbackSize, flags);
}

void EditorConsolePanel::DrawInputLine()
{
	if (m_bFocusInput)
	{
		ImGui::SetKeyboardFocusHere();
		m_bFocusInput = false;
	}

	ImGui::SetNextItemWidth(-1.0f);
	const ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCharFilter;
	const bool bInputTextWithHint = ImGui::InputTextWithHint("##EditorConsoleCommandInput", "Enter command", &m_input, flags, &HandleInput, this);
	if (bInputTextWithHint)
	{
		SubmitLine(m_input);
		m_input.clear();
		m_bFocusInput = true;
	}
}
