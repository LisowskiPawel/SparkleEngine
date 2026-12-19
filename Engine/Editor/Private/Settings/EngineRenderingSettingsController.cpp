#include "PCH.h"

#include "Settings/EngineRenderingSettingsController.h"

#include <utility>

EngineRenderingSettingsController::EngineRenderingSettingsController(EngineRenderingSettingsState state, CommitHandler commitHandler, RefreshHandler refreshHandler) :
    m_state(std::move(state)),
    m_bSessionPreferHighPerformanceAdapter(m_state.bPreferHighPerformanceAdapter),
    m_commitHandler(std::move(commitHandler)),
    m_refreshHandler(std::move(refreshHandler))
{
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	m_sessionStartupCaptureProvider = m_state.StartupCaptureProvider;
#endif
}

void EngineRenderingSettingsController::RefreshFromRuntimeState() noexcept
{
	if (!m_refreshHandler)
	{
		return;
	}
	m_state = m_refreshHandler();
}

void EngineRenderingSettingsController::Commit(EngineRenderingSettingsState draft)
{
	if (!m_commitHandler)
	{
		m_lastError = "Settings persistence is unavailable.";
		return;
	}

	try
	{
		m_commitHandler(draft);
		m_state = draft;
		m_lastError.clear();
	}
	catch (const std::exception& error)
	{
		m_lastError = error.what();
	}
}

void EngineRenderingSettingsController::ResetDefaults()
{
	Commit(EngineRenderingSettingsState{});
}

bool EngineRenderingSettingsController::HasPendingRestart() const noexcept
{
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	if (m_sessionStartupCaptureProvider != m_state.StartupCaptureProvider)
	{
		return true;
	}
#endif
	return m_bSessionPreferHighPerformanceAdapter != m_state.bPreferHighPerformanceAdapter;
}
