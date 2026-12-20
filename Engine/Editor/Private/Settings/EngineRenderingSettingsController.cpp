#include "PCH.h"

#include "Settings/EngineRenderingSettingsController.h"

#include <utility>

EngineRenderingSettingsController::EngineRenderingSettingsController(CommitHandler commitHandler, RefreshHandler refreshHandler) :
	m_state(refreshHandler ? refreshHandler() : EngineRenderingSettingsState{}),
	m_bSessionPreferHighPerformanceAdapter(m_state.bPreferHighPerformanceAdapter),
	m_commitHandler(std::move(commitHandler)),
	m_refreshHandler(std::move(refreshHandler))
{
}

void EngineRenderingSettingsController::RefreshFromRuntimeState() noexcept
{
	if (m_refreshHandler)
	{
		m_state = m_refreshHandler();
	}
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
	return m_bSessionPreferHighPerformanceAdapter != m_state.bPreferHighPerformanceAdapter;
}
