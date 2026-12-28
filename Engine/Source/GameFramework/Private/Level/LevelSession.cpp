// Owns which level is active and runs level changes and saves to completion.

#include "GameFramework/Public/Level/LevelSession.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "GameFramework/Public/World/GameWorld.h"
#include "Level/LevelDiscovery.h"
#include "Level/LevelSaveOperation.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "SceneLoading/SceneLoadRun.h"

#include <exception>
#include <format>
#include <ranges>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_levelSessionLogger, "GameFramework.LevelSession");

LevelSession::LevelSession(GameWorld& world, const TaskLanes& tasks) :
	m_gameWorld(world),
	m_levels(DiscoverProjectLevels()),
	m_tasks(tasks)
{
	std::string startupLevel;
	Environment::TryGetVariable("SPARKLE_STARTUP_LEVEL", startupLevel);
	RequestLevelChange(startupLevel.empty() ? std::string_view("Empty") : std::string_view(startupLevel));
}

LevelSession::~LevelSession() noexcept = default;

std::vector<std::string> LevelSession::GetRegisteredLevelNames() const
{
	const auto names = std::views::keys(m_levels);
	std::vector<std::string> registeredLevelNames = {names.begin(), names.end()};
	return registeredLevelNames;
}

std::string_view LevelSession::GetActiveLevelName() const noexcept
{
	const auto activeLevelName = HasActiveLevel() ? std::string_view(m_level->Name) : std::string_view{};
	return activeLevelName;
}

bool LevelSession::HasActiveLevel() const noexcept
{
	const bool bActiveLevel = m_level != nullptr && m_load == nullptr;
	return bActiveLevel;
}

bool LevelSession::IsLevelChangeInProgress() const noexcept
{
	const bool bLevelChangeInProgress = m_load != nullptr;
	return bLevelChangeInProgress;
}

void LevelSession::RequestLevelChange(std::string_view requestedLevelName) noexcept
{
	const bool bRequestedLevelNameEmpty = requestedLevelName.empty();
	if (bRequestedLevelNameEmpty)
	{
		return;
	}

	const auto found = m_levels.find(requestedLevelName);
	const bool bMissingFound = found == m_levels.end();
	if (bMissingFound)
	{
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document.", requestedLevelName);
		SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "{}", m_lastLoadDiagnostic);
		return;
	}

	LevelDesc* requestedLevel = &found->second;
	const bool bAlreadyActive = requestedLevel == m_level && HasActiveLevel();
	if (bAlreadyActive)
	{
		m_pendingLevelChange = nullptr;
	}
	else
	{
		const bool bChangeRequested = requestedLevel != m_level || m_pendingLevelChange;
		if (bChangeRequested)
		{
			m_pendingLevelChange = requestedLevel;
		}
	}
}

void LevelSession::RequestLevelReload() noexcept
{
	const bool bHasPendingLevelChange = static_cast<bool>(m_pendingLevelChange);
	if (!bHasPendingLevelChange)
	{
		m_pendingLevelChange = m_level;
	}
}

void LevelSession::ProcessPendingLevelChange() noexcept
{
	const bool bHasSave = static_cast<bool>(m_save);
	if (bHasSave)
	{
		const bool bIsSettled = m_save->IsSettled();
		if (!bIsSettled)
		{
			return;
		}

		CompleteLevelSave();
	}

	try
	{
		const bool bHasLoad = static_cast<bool>(m_load);
		if (bHasLoad)
		{
			CompleteLevelChange();
		}

		const bool bStartLoading = m_pendingLevelChange && !m_load;
		if (bStartLoading)
		{
			m_level = std::exchange(m_pendingLevelChange, nullptr);
			m_lastLoadDiagnostic.clear();
			m_gameWorld.RetireLevel();

			m_loadStart = std::chrono::steady_clock::now();
			const std::uint32_t identity = m_gameWorld.GetNextLevelIdentity();
			auto* const blockingIo = m_tasks.GetBlockingIo();
			auto load = std::make_unique<SceneLoadRun>(blockingIo, *m_level, identity);
			load->Start();
			m_load = std::move(load);
			CompleteLevelChange();
		}
	}
	catch (const std::exception& error)
	{
		SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "Level load failed. {}", error.what());
		RejectLevelLoad(error.what());
	}
	catch (...)
	{
		SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "Level load failed for an unknown reason.");
		RejectLevelLoad("Unknown scene load failure.");
	}
}

void LevelSession::RejectLevelLoad(std::string diagnostic) noexcept
{
	m_gameWorld.RetireLevel();
	m_lastLoadDiagnostic = std::move(diagnostic);
	m_level = nullptr;
}

void LevelSession::CompleteLevelChange()
{
	const bool bCancel = m_pendingLevelChange != nullptr;
	if (bCancel)
	{
		m_load->Cancel();
	}

	const bool bIsSettled = m_load->IsSettled();
	if (!bIsSettled)
	{
		return;
	}

	std::unique_ptr<SceneLoadRun> settled = std::move(m_load);
	if (bCancel)
	{
		RejectLevelLoad({});
		return;
	}

	std::unique_ptr<GameWorldState> world = settled->TakeWorld();
	m_gameWorld.InstallLevel(std::move(world));

	const std::chrono::duration<double> loadTime = std::chrono::steady_clock::now() - m_loadStart;
	SPDLOG_LOGGER_INFO(g_levelSessionLogger, "Level '{}' opened in {:.2f} s.", m_level->Name, loadTime.count());
	m_lastLoadDiagnostic.clear();
	m_levelChanged.Broadcast(std::string_view(m_level->Name));
}

bool LevelSession::CanSaveActiveLevel() const
{
	const bool bHasSourceDocument = HasActiveLevel() && !m_level->SourcePath.empty();
	const bool bSessionAvailable = !m_pendingLevelChange && !m_save;
	const bool bCanSave = bHasSourceDocument && bSessionAvailable;
	const bool bSaveActiveLevel = bCanSave && CanWriteLevelDocument(m_level->SourcePath);
	return bSaveActiveLevel;
}

bool LevelSession::SaveActiveLevel() noexcept
{
	try
	{
		const bool bCanSaveActiveLevel = CanSaveActiveLevel();
		if (!bCanSaveActiveLevel)
		{
			return false;
		}

		enki::TaskScheduler* ioLane = m_tasks.GetBlockingIo();
		LevelDesc description = m_gameWorld.CaptureLevelSave(*m_level);
		m_save = std::make_unique<LevelSaveOperation>(std::move(description), ioLane);
		m_save->Submit();

		// Without workers the document is already written.
		const bool bSaveActiveLevel = ioLane ? true : CompleteLevelSave();
		return bSaveActiveLevel;
	}
	catch (const std::exception& error)
	{
		m_lastLoadDiagnostic = std::string("Level save failed. ") + error.what();
		return false;
	}
}

bool LevelSession::CompleteLevelSave() noexcept
{
	std::unique_ptr<LevelSaveOperation> settled = std::move(m_save);
	try
	{
		settled->Accept(*m_level);
		m_lastLoadDiagnostic.clear();
		return true;
	}
	catch (const std::exception& error)
	{
		m_lastLoadDiagnostic = std::string("Level save failed. ") + error.what();
	}
	catch (...)
	{
		m_lastLoadDiagnostic = "Unknown level save failure.";
	}

	SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "{}", m_lastLoadDiagnostic);
	return false;
}
