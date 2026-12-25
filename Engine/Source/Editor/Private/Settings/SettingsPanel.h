// The settings window: where the user changes saved engine settings and learns when one needs a restart.

#pragma once

#include "Core/Public/Console/CVarControl.h"

#include <functional>
#include <string>

class SettingsPanel final
{
public:
	// The executor outlives the panel.
	SettingsPanel(const CVarControlExecutor& variables, std::function<void()> requestRestart);

	void Open() noexcept { m_bIsOpen = true; }

	void BuildUI(bool bDisableInteraction);

private:
	void Submit(CVarControlRequest edits);
	void DrawControls(bool bDisableInteraction);

	const CVarControlExecutor& m_variables;
	// The adapter preference the device was created with; another value applies after a restart.
	const bool m_bSessionPreferHighPerformanceAdapter;
	std::function<void()> m_restartHandler;
	std::string m_editError;
	std::string m_sectionFilter;
	bool m_bIsOpen = false;
};
