#include "PCH.h"
#include "Level/LevelSession.h"
#include "Core/Public/Paths/FileSystemPaths.h"

#include "Environment/EnvironmentVariables.h"
#include "Level/LevelAsset.h"
#include "Level/LevelRegistry.h"
#include "Level/LevelSaveOperation.h"
#include "Level/Loading/SceneLoadRun.h"
#include "World/GameWorld.h"

#include <utility>
#include <format>
#include <exception>

LevelSession::LevelSession(GameWorld& world, enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop) :
    m_gameWorld(world),
    m_levelRegistry(std::make_unique<LevelRegistry>(Filesystem::GetProjectPath())),
    m_io(io),
    m_cpu(cpu),
    m_stop(parentStop)
{
	InitializeStartupLevel();
}

LevelSession::~LevelSession() noexcept
{
	m_load.reset();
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
	RequestLevelChange(requestedName.empty() ? std::string_view("Empty") : std::string_view(requestedName));
}

std::vector<std::string> LevelSession::GetRegisteredLevelNames() const
{
	return m_levelRegistry->GetLevelNames();
}

std::string_view LevelSession::GetActiveLevelName() const noexcept
{
	return HasActiveLevel() ? m_level->GetName() : std::string_view{};
}

bool LevelSession::HasActiveLevel() const noexcept
{
	return m_level && m_gameWorld.HasPublishedLevel();
}

bool LevelSession::IsLevelChangeInProgress() const noexcept
{
	return m_level && !m_gameWorld.HasPublishedLevel();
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
	if (requestedLevel == m_level)
	{
		if (HasActiveLevel())
		{
			m_pendingLevelChange = nullptr;
			return;
		}
		if (!m_pendingLevelChange)
		{
			return;
		}
	}
	m_pendingLevelChange = requestedLevel;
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
	if (IsLevelChangeInProgress())
	{
		CompleteLevelChange();
		if (IsLevelChangeInProgress())
		{
			return;
		}
	}
	if (m_pendingLevelChange && !m_stop.stop_requested())
	{
		StartLevelChange(*std::exchange(m_pendingLevelChange, nullptr));
		if (IsLevelChangeInProgress())
		{
			CompleteLevelChange();
		}
	}
}

void LevelSession::StartLevelChange(LevelAsset& requestedLevel) noexcept
{
	m_level = &requestedLevel;
	m_lastLoadDiagnostic.clear();
	m_gameWorld.RetireLevel();

	try
	{
		auto load = std::make_unique<Assets::SceneLoadRun>(m_io, m_cpu, m_stop, requestedLevel.GetDescription());
		load->Start();
		m_load = std::move(load);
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
	m_level = nullptr;
}

bool LevelSession::ShouldCancelLoad() const noexcept
{
	return m_pendingLevelChange || m_stop.stop_requested();
}

void LevelSession::CompleteLevelChange() noexcept
{
	try
	{
		if (m_load)
		{
			if (ShouldCancelLoad())
			{
				m_load->Cancel();
			}
			if (!m_load->IsSettled())
			{
				return;
			}
		}
		if (ShouldCancelLoad())
		{
			m_load.reset();
			RejectLevelLoad({});
			return;
		}
		if (auto settled = std::move(m_load))
		{
			m_gameWorld.BeginLevelInstallation(settled->TakePackage());
			return;
		}
		if (m_gameWorld.AdvanceLevelInstallation())
		{
			if (m_stop.stop_requested())
			{
				RejectLevelLoad({});
				return;
			}
			m_lastLoadDiagnostic.clear();
			m_levelChanged.Broadcast(m_level->GetName());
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

bool LevelSession::CanSaveActiveLevel() const
{
	const bool bHasSourceDocument = HasActiveLevel() && m_level->HasSourceDocument();
	const bool bSessionAvailable = !m_pendingLevelChange && !m_save;
	return bHasSourceDocument && bSessionAvailable && HasLevelAuthoringWorkspace();
}

bool LevelSession::SaveActiveLevel() noexcept
{
	try
	{
		if (!CanSaveActiveLevel())
		{
			return false;
		}

		auto description = m_gameWorld.CaptureLevelSave(m_level->GetDescription());
		m_save = std::make_unique<LevelSaveOperation>(*m_level, std::move(description), m_io, m_stop);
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
