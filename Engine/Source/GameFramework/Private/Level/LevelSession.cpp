// Owns which level is active and runs level changes and saves to completion.

#include "GameFramework/Public/Level/LevelSession.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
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
	m_levels(DiscoverLevels(Filesystem::GetProjectPath())),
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
	return {names.begin(), names.end()};
}

std::string_view LevelSession::GetActiveLevelName() const noexcept
{
	return HasActiveLevel() ? std::string_view(m_level->name) : std::string_view{};
}

bool LevelSession::HasActiveLevel() const noexcept
{
	return m_level != nullptr && m_load == nullptr;
}

bool LevelSession::IsLevelChangeInProgress() const noexcept
{
	return m_load != nullptr;
}

void LevelSession::RequestLevelChange(std::string_view requestedLevelName) noexcept
{
	if (requestedLevelName.empty())
	{
		return;
	}
	const auto found = m_levels.find(requestedLevelName);
	if (found == m_levels.end())
	{
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document.", requestedLevelName);
		SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "{}", m_lastLoadDiagnostic);
		return;
	}
	LevelDesc* requestedLevel = &found->second;
	if (requestedLevel == m_level && HasActiveLevel())
	{
		m_pendingLevelChange = nullptr;
	}
	else if (requestedLevel != m_level || m_pendingLevelChange)
	{
		m_pendingLevelChange = requestedLevel;
	}
}

void LevelSession::RequestLevelReload() noexcept
{
	if (!m_pendingLevelChange)
	{
		m_pendingLevelChange = m_level;
	}
}

void LevelSession::ProcessPendingLevelChange() noexcept
{
	if (m_save)
	{
		if (!m_save->IsSettled())
		{
			return;
		}
		CompleteLevelSave();
	}
	try
	{
		if (m_load)
		{
			CompleteLevelChange();
		}
		if (m_pendingLevelChange && !m_load)
		{
			m_level = std::exchange(m_pendingLevelChange, nullptr);
			m_lastLoadDiagnostic.clear();
			m_gameWorld.RetireLevel();

			m_loadStart = std::chrono::steady_clock::now();
			const std::uint32_t identity = m_gameWorld.GetNextLevelIdentity();
			auto load = std::make_unique<SceneLoadRun>(m_tasks.GetBlockingIo(), *m_level, identity);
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
	if (!m_load->IsSettled())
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
	SPDLOG_LOGGER_INFO(g_levelSessionLogger, "Level '{}' opened in {:.2f} s.", m_level->name, loadTime.count());
	m_lastLoadDiagnostic.clear();
	m_levelChanged.Broadcast(std::string_view(m_level->name));
}

bool LevelSession::CanSaveActiveLevel() const
{
	const bool bHasSourceDocument = HasActiveLevel() && !m_level->sourcePath.empty();
	const bool bSessionAvailable = !m_pendingLevelChange && !m_save;
	const bool bCanSave = bHasSourceDocument && bSessionAvailable;
	return bCanSave && CanWriteLevelDocument(m_level->sourcePath);
}

bool LevelSession::SaveActiveLevel() noexcept
{
	try
	{
		if (!CanSaveActiveLevel())
		{
			return false;
		}

		enki::TaskScheduler* ioLane = m_tasks.GetBlockingIo();
		LevelDesc description = m_gameWorld.CaptureLevelSave(*m_level);
		m_save = std::make_unique<LevelSaveOperation>(std::move(description), ioLane);
		m_save->Submit();
		// Without workers the document is already written.
		return ioLane ? true : CompleteLevelSave();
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
