// Owns which level is active and runs level changes and saves to completion.

#include "GameFramework/Public/Level/LevelSession.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "GameFramework/Public/World/GameWorld.h"
#include "Level/LevelRegistry.h"
#include "Level/LevelSaveOperation.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "SceneLoading/SceneLoadRun.h"
#include "World/GameWorldState.h"

#include <utility>
#include <format>
#include <exception>

LevelSession::LevelSession(GameWorld& world, const TaskLanes& tasks) :
    m_gameWorld(world),
    m_levelRegistry(std::make_unique<LevelRegistry>(Filesystem::GetProjectPath())),
    m_tasks(tasks)
{
	std::string startupLevel;
	Environment::TryGetVariable("SPARKLE_STARTUP_LEVEL", startupLevel);
	RequestLevelChange(startupLevel.empty() ? std::string_view("Empty") : std::string_view(startupLevel));
}

LevelSession::~LevelSession() noexcept = default;

std::vector<std::string> LevelSession::GetRegisteredLevelNames() const
{
	return m_levelRegistry->GetLevelNames();
}

std::string_view LevelSession::GetActiveLevelName() const noexcept
{
	return HasActiveLevel() ? std::string_view(m_level->name) : std::string_view{};
}

bool LevelSession::HasActiveLevel() const noexcept
{
	return m_gameWorld.m_state != nullptr;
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
	LevelDesc* requestedLevel = m_levelRegistry->FindLevel(requestedLevelName);
	if (!requestedLevel)
	{
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document.", requestedLevelName);
		return;
	}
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
		if (m_pendingLevelChange)
		{
			m_save->Cancel();
		}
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

			const auto identity = m_gameWorld.GetNextLevelIdentity();
			auto load = std::make_unique<SceneLoadRun>(m_tasks.GetBlockingIo(), m_tasks.GetBackground(), *m_level, identity);
			load->Start();
			m_load = std::move(load);
			CompleteLevelChange();
		}
	}
	catch (const std::exception& error)
	{
		RejectLevelLoad(error.what());
	}
	catch (...)
	{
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

	auto settled = std::move(m_load);
	if (bCancel)
	{
		RejectLevelLoad({});
		return;
	}

	auto world = settled->TakeWorld();
	m_gameWorld.InstallLevel(std::move(world));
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

		enki::TaskScheduler* io = m_tasks.GetBlockingIo();
		auto description = m_gameWorld.m_state->CaptureLevelSave(*m_level);
		m_save = std::make_unique<LevelSaveOperation>(std::move(description), io);
		m_save->Submit();
		return io ? true : CompleteLevelSave();
	}
	catch (const std::exception& error)
	{
		m_lastLoadDiagnostic = std::string("Level save failed. ") + error.what();
		return false;
	}
}

bool LevelSession::CompleteLevelSave() noexcept
{
	auto settled = std::move(m_save);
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
	return false;
}
