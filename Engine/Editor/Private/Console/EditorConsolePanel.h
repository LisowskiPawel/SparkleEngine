#pragma once

#include <array>
#include <string>

class ConsoleSession;
struct ImGuiInputTextCallbackData;
struct ImVec2;

class EditorConsolePanel final
{
public:
	explicit EditorConsolePanel(ConsoleSession& session) noexcept;

	void ToggleOpen() noexcept;
	float GetDockHeight(float availableHeight) const noexcept;
	void BuildUI(ImVec2 position, ImVec2 size, bool bDisableInteraction);
	void RequestFocus() noexcept;

private:
	static int HandleInputHistory(ImGuiInputTextCallbackData* data);

	void SubmitInput();
	void DrawToolbar(bool bDisableInteraction);
	void DrawScrollback();
	void DrawInputLine(bool bDisableInteraction);
	void BuildOutputTextBuffer();

	ConsoleSession& m_session;
	std::string m_outputTextBuffer;
	std::array<char, 512> m_inputBuffer{};
	std::array<char, 128> m_filterBuffer{};
	bool m_bIsOpen = false;
	bool m_bFocusInput = false;
};
