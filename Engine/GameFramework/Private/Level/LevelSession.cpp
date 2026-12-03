#include "PCH.h"
#include "Level/LevelSession.h"
#include "Core/Public/Paths/FileSystemPaths.h"

#include "Environment/EnvironmentVariables.h"
#include "Level/LevelAsset.h"
#include "Level/LevelRegistry.h"
#include "Level/LevelSaveOperation.h"
#include "Level/Loading/SceneLoadExecutor.h"
#include "World/GameWorld.h"

#include <utility>
#include <format>
#include <exception>

LevelSession::LevelSession(GameWorld& world, enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop) :
    m_gameWorld(world),
    m_levelRegistry(std::make_unique<LevelRegistry>(Filesystem::GetProjectPath())),
    m_loadExecutor(std::make_unique<Assets::SceneLoadExecutor>(io, cpu, parentStop)),
    m_io(io),
    m_stop(parentStop)
{
	InitializeStartupLevel();
}

LevelSession::~LevelSession() noexcept
{
	m_loadExecutor.reset();
	if (m_gameWorld.IsInstallingLevel())
	{
		m_gameWorld.RetireLevel();
	}
	if (m_save)
	{
		m_save->Cancel();
		m_save->Wait();
		CompleteLevelSave();
	}
}

void LevelSession::InitializeStartupLevel() noexcept
{
	std::string requestedName;
	Environment::TryGetVariable("SPARKLE_STARTUP_LEVEL", requestedName);
	const std::string_view startupName = requestedName.empty() ? m_levelRegistry->GetDefaultLevelName() : std::string_view(requestedName);
	LevelAsset* startupLevel = m_levelRegistry->FindLevel(startupName);
	if (!startupLevel && !requestedName.empty())
	{
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document.", requestedName);
		return;
	}
	if (!startupLevel)
	{
		return;
	}
	m_pendingLevelChange = startupLevel;
}

std::vector<std::string> LevelSession::GetRegisteredLevelNames() const
{
	return m_levelRegistry->GetLevelNames();
}

std::string_view LevelSession::GetActiveLevelName() const noexcept
{
	return HasActiveLevel() ? m_activeLevel->GetName() : std::string_view{};
}

void LevelSession::RequestLevelChange(std::string_view requestedLevelName) noexcept
{
	if (requestedLevelName.empty())
	{
		return;
	}
	LevelAsset* requestedLevel = m_levelRegistry->FindLevel(requestedLevelName);
	if (!requestedLevel)
	{
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document.", requestedLevelName);
		return;
	}
	if (HasActiveLevel() && m_activeLevel == requestedLevel)
	{
		m_pendingLevelChange = nullptr;
		return;
	}
	if (!m_pendingLevelChange && m_loadingLevel == requestedLevel)
	{
		return;
	}
	m_pendingLevelChange = requestedLevel;
}

void LevelSession::RequestLevelReload() noexcept
{
	if (!m_pendingLevelChange)
	{
		m_pendingLevelChange = m_loadingLevel ? m_loadingLevel : m_activeLevel;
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
	if (m_pendingLevelChange && m_bLevelChangeInProgress)
	{
		m_loadExecutor->Cancel();
		CompleteLevelChange();
		if (m_bLevelChangeInProgress)
		{
			return;
		}
	}
	if (m_pendingLevelChange && !m_stop.stop_requested())
	{
		LevelAsset* requestedLevel = m_pendingLevelChange;
		m_pendingLevelChange = nullptr;
		StartLevelChange(*requestedLevel);
	}
	CompleteLevelChange();
}

void LevelSession::StartLevelChange(LevelAsset& requestedLevel) noexcept
{
	m_loadingLevel = &requestedLevel;
	m_bLevelChangeInProgress = true;
	m_lastLoadDiagnostic.clear();
	m_gameWorld.RetireLevel();

	try
	{
		LevelChangeStartedEventArgs startedArgs;
		startedArgs.previousLevelName = m_activeLevel ? m_activeLevel->GetName() : std::string_view{};
		startedArgs.requestedLevelName = requestedLevel.GetName();
		m_levelChangeEvents.OnLevelChangeStarted.Broadcast(startedArgs);
		m_levelChangeEvents.OnLevelWillLoad.Broadcast(startedArgs.requestedLevelName);
		m_loadExecutor->Start(requestedLevel.GetDescription());
	}
	catch (const std::exception& error)
	{
		RejectLevelLoad(error.what());
	}
}

void LevelSession::RejectLevelLoad(std::string diagnostic) noexcept
{
	m_gameWorld.RetireLevel();
	m_lastLoadDiagnostic = std::move(diagnostic);
	m_activeLevel = nullptr;
	m_loadingLevel = nullptr;
	m_bLevelChangeInProgress = false;
}

void LevelSession::PublishLoadedLevel()
{
	LevelChangedEventArgs changedArgs;
	changedArgs.previousLevelName = m_activeLevel ? m_activeLevel->GetName() : std::string_view{};
	changedArgs.activeLevelName = m_loadingLevel->GetName();
	m_activeLevel = std::exchange(m_loadingLevel, nullptr);
	m_bLevelChangeInProgress = false;
	m_lastLoadDiagnostic.clear();

	m_levelChangeEvents.OnLevelChanged.Broadcast(changedArgs);
}

void LevelSession::CompleteLevelChange() noexcept
{
	try
	{
		const bool bDiscard = m_pendingLevelChange || m_stop.stop_requested();
		if (m_gameWorld.IsInstallingLevel())
		{
			if (bDiscard)
			{
				RejectLevelLoad({});
			}
			else if (m_gameWorld.AdvanceLevelInstallation())
			{
				if (m_stop.stop_requested())
				{
					RejectLevelLoad({});
				}
				else
				{
					PublishLoadedLevel();
				}
			}
			return;
		}

		auto completion = m_loadExecutor->ConsumeSettled();
		if (!completion)
		{
			return;
		}
		if (bDiscard || completion->Status != Assets::SceneLoadStatus::Ready)
		{
			RejectLevelLoad(std::move(completion->Diagnostic));
			return;
		}
		m_gameWorld.BeginLevelInstallation(std::move(completion->Package));
	}
	catch (const std::exception& error)
	{
		RejectLevelLoad(error.what());
	}
}

bool LevelSession::CanSaveActiveLevel() const
{
	const bool bHasSourceDocument = m_activeLevel && m_activeLevel->HasSourceDocument();
	const bool bLevelChangeRequested = m_pendingLevelChange || m_bLevelChangeInProgress;
	return bHasSourceDocument && !bLevelChangeRequested && !m_save && HasLevelAuthoringWorkspace();
}

bool LevelSession::SaveActiveLevel() noexcept
{
	try
	{
		if (!CanSaveActiveLevel())
		{
			return false;
		}

		auto description = m_gameWorld.CaptureLevelSave(m_activeLevel->GetDescription());
		m_save = std::make_unique<LevelSaveOperation>(*m_activeLevel, std::move(description), m_io, m_stop);
		m_save->Submit();
		return m_io ? true : CompleteLevelSave();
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
		settled->Accept(*m_activeLevel);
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
