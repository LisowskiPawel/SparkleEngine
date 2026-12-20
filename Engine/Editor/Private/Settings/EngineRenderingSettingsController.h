#pragma once

#include "Renderer/Public/Settings/EngineRenderingSettings.h"

#include <functional>
#include <string>

class EngineRenderingSettingsController final
{
public:
	using CommitHandler = std::function<void(EngineRenderingSettingsState)>;

	using RefreshHandler = std::function<EngineRenderingSettingsState()>;

	EngineRenderingSettingsController(CommitHandler commitHandler, RefreshHandler refreshHandler);

	const EngineRenderingSettingsState& GetState() const noexcept { return m_state; }

	void RefreshFromRuntimeState() noexcept;

	bool HasPendingRestart() const noexcept;

	const std::string& GetLastError() const noexcept { return m_lastError; }

	void ResetDefaults();

	void Commit(EngineRenderingSettingsState draft);

private:
	EngineRenderingSettingsState m_state{};
	std::string m_lastError;
	bool m_bSessionPreferHighPerformanceAdapter = true;
	CommitHandler m_commitHandler;
	RefreshHandler m_refreshHandler;
};
