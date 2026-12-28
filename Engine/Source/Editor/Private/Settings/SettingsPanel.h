// The settings window: where the user changes saved engine settings and learns when one needs a restart.

#pragma once

#include "Core/Public/Console/ConsoleVariableControl.h"

#include <functional>
#include <string>

class SettingsPanel final
{
public:
	// The executor outlives the panel.
	SettingsPanel(const ConsoleVariableControlExecutor& variables, std::function<void()> requestRestart);

	void Open() noexcept { m_bIsOpen = true; }

	void Draw();

private:
	void Submit(ConsoleVariableControlRequest edits);
	void DrawControls();

	// Draws the rendering sections that match the search text and appends the user's edits.
	void DrawRenderingSettings(ConsoleVariableControlRequest& edits) const;

	const ConsoleVariableControlExecutor& m_variables;

	// The adapter preference the device was created with; another value applies after a restart.
	const bool m_bSessionPreferHighPerformanceAdapter;
	std::function<void()> m_restartHandler;
	std::string m_editError;
	std::string m_sectionFilter;
	bool m_bIsOpen = false;
};
