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
	if (m_activeLevel == requestedLevel)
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
	if (m_loadingLevel)
	{
		CompleteLevelChange();
		if (m_loadingLevel)
		{
			return;
		}
	}
	if (m_pendingLevelChange && !m_stop.stop_requested())
	{
		StartLevelChange(*std::exchange(m_pendingLevelChange, nullptr));
		if (m_loadingLevel)
		{
			CompleteLevelChange();
		}
	}
}

void LevelSession::StartLevelChange(LevelAsset& requestedLevel) noexcept
{
	m_loadingLevel = &requestedLevel;
	m_activeLevel = nullptr;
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
	m_activeLevel = nullptr;
	m_loadingLevel = nullptr;
}

void LevelSession::PublishLoadedLevel()
{
	m_activeLevel = std::exchange(m_loadingLevel, nullptr);
	m_lastLoadDiagnostic.clear();

	m_levelChanged.Broadcast(m_activeLevel->GetName());
}

void LevelSession::CompleteLevelChange() noexcept
{
	try
	{
		if (m_load)
		{
			if (m_pendingLevelChange || m_stop.stop_requested())
			{
				m_load->Cancel();
			}
			if (!m_load->IsSettled())
			{
				return;
			}
			auto settled = std::move(m_load);
			if (m_pendingLevelChange || m_stop.stop_requested())
			{
				RejectLevelLoad({});
				return;
			}
			m_gameWorld.BeginLevelInstallation(settled->TakePackage());
			return;
		}
		if (m_pendingLevelChange || m_stop.stop_requested())
		{
			RejectLevelLoad({});
			return;
		}
		if (m_gameWorld.AdvanceLevelInstallation())
		{
			if (m_stop.stop_requested())
			{
				RejectLevelLoad({});
				return;
			}
			PublishLoadedLevel();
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
	const bool bHasSourceDocument = m_activeLevel && m_activeLevel->HasSourceDocument();
	return bHasSourceDocument && !m_pendingLevelChange && !m_save && HasLevelAuthoringWorkspace();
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
