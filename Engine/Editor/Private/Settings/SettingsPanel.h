#pragma once

#include "Renderer/Public/Settings/EngineRenderingSettings.h"

#include <functional>
#include <string>

class SettingsPanel final
{
public:
	using CommitHandler = std::function<void(EngineRenderingSettingsState)>;
	using CaptureHandler = std::function<EngineRenderingSettingsState()>;

	SettingsPanel(CommitHandler commit, CaptureHandler capture, std::function<void()> requestRestart);

	const EngineRenderingSettingsState& GetState() const noexcept { return m_state; }

	void Open() noexcept;
	void BuildUI(bool bDisableInteraction);

private:
	void Commit(EngineRenderingSettingsState draft);
	void DrawControls(bool bDisableInteraction);

	EngineRenderingSettingsState m_state;
	const bool m_bSessionPreferHighPerformanceAdapter;
	CommitHandler m_commit;
	CaptureHandler m_capture;
	std::function<void()> m_restartHandler;
	std::string m_saveError;
	std::string m_sectionFilter;
	bool m_bIsOpen = false;
};
