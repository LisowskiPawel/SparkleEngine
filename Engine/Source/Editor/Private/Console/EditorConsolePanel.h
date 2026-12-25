// The editor console: where the user types commands and reads what the engine reported.

#pragma once

#include "Console/ConsoleCommands.h"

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
	static int HandleInput(ImGuiInputTextCallbackData* data);

	void DrawScrollback();
	void DrawInputLine(bool bDisableInteraction);
	void SubmitLine(std::string_view line);
	std::optional<std::string_view> NavigateHistory(bool bPrevious, std::string_view currentLine);

	ConsoleCommandActions m_actions;
	std::deque<std::string> m_history;
	std::string m_pendingLine;
	std::size_t m_historyPosition = 0;
	std::string m_scrollback;
	std::string m_input;
	bool m_bIsOpen = false;
	bool m_bFocusInput = false;
};
