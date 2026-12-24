#pragma once

#include "Console/ConsoleCommands.h"

#include <array>
#include <deque>
#include <optional>

struct ImGuiInputTextCallbackData;
struct ImVec2;

class EditorConsolePanel final
{
public:
	explicit EditorConsolePanel(ConsoleCommandActions actions);

	bool CanCompileShaders() const noexcept { return static_cast<bool>(m_actions.CompileShaders); }

	void CompileShaders(bool bGenerateSymbols);
	void Append(ConsoleOutputRecord record);
	void ToggleOpen() noexcept;
	float GetDockHeight(float availableHeight) const noexcept;
	void BuildUI(ImVec2 position, ImVec2 size, bool bDisableInteraction);
	void RequestFocus() noexcept;

private:
	static int HandleInputHistory(ImGuiInputTextCallbackData* data);

	void DrawScrollback();
	void DrawInputLine(bool bDisableInteraction);
	void SubmitLine(std::string_view line);
	void AppendResult(ConsoleOutputRecord result);
	std::optional<std::string_view> NavigateHistory(bool bPrevious, std::string_view currentLine);

	ConsoleCommandActions m_actions;
	std::deque<std::string> m_history;
	std::string m_pendingLine;
	std::size_t m_historyPosition = 0;
	std::string m_scrollback;
	std::deque<std::size_t> m_recordLengths;
	std::array<char, 512> m_inputBuffer{};
	bool m_bIsOpen = false;
	bool m_bFocusInput = false;
};
