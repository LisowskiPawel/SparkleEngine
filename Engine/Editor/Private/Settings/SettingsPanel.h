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
	EngineRenderingSettingsController& m_renderingSettings;
	std::function<void()> m_restartHandler;
	std::string m_sectionFilter;
	bool m_bIsOpen = false;
};
