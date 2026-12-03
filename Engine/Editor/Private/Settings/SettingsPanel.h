#pragma once

#include <functional>
#include <string>

class EngineRenderingSettingsController;

class SettingsPanel final
{
public:
	SettingsPanel(EngineRenderingSettingsController& renderingSettings, std::function<void()> requestRestart);
	void Open() noexcept;
	void BuildUI(bool bDisableInteraction);

private:
	bool BeginWindow();
	void DrawRestartBar(float restartBarHeight);
	void DrawToolbar(bool bDisableInteraction);
	EngineRenderingSettingsController& m_renderingSettings;
	std::function<void()> m_restartHandler;
	std::string m_filterText;
	bool m_bIsOpen = false;
};
