#include "GameFramework/Public/Level/LevelSession.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Level/LevelAsset.h"
#include "Level/LevelRegistry.h"
#include "Level/LevelSaveOperation.h"
#include "Level/Loading/SceneLoadRun.h"
#include "GameFramework/Public/World/GameWorld.h"
#include "World/GameWorldState.h"

#include <utility>
#include <format>
#include <exception>

LevelSession::LevelSession(GameWorld& world, enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::stop_token parentStop) :
	m_gameWorld(world),
	m_levelRegistry(std::make_unique<LevelRegistry>(Filesystem::GetProjectPath())),
	m_io(io),
	m_cpu(cpu),
	m_stop(parentStop)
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
	return HasActiveLevel() ? std::string_view(m_level->Description.name) : std::string_view{};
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
	LevelAsset* requestedLevel = m_levelRegistry->FindLevel(requestedLevelName);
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
		const bool bStartLoad = m_pendingLevelChange && !m_load;
		if (bStartLoad && !m_stop.stop_requested())
		{
			m_level = std::exchange(m_pendingLevelChange, nullptr);
			m_lastLoadDiagnostic.clear();
			m_gameWorld.RetireLevel();

			const auto identity = m_gameWorld.GetNextLevelIdentity();
			auto load = std::make_unique<Assets::SceneLoadRun>(m_io, m_cpu, m_stop, m_level->Description, identity);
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
	const bool bCancel = m_pendingLevelChange || m_stop.stop_requested();
	if (bCancel)
	{
		m_load->Cancel();
	}
	if (!m_load->IsSettled())
	{
		return;
	}

	auto settled = std::move(m_load);
	if (bCancel || m_stop.stop_requested())
	{
		RejectLevelLoad({});
		return;
	}
	m_gameWorld.InstallLevel(settled->TakeWorld());
	if (m_stop.stop_requested())
	{
		RejectLevelLoad({});
		return;
	}
	m_lastLoadDiagnostic.clear();
	m_levelChanged.Broadcast(std::string_view(m_level->Description.name));
}

bool LevelSession::CanSaveActiveLevel() const
{
	const bool bHasSourceDocument = HasActiveLevel() && !m_level->SourcePath.empty();
	const bool bSessionAvailable = !m_pendingLevelChange && !m_save;
	const bool bCanSave = bHasSourceDocument && bSessionAvailable;
	return bCanSave && CanWriteLevelDocument(m_level->SourcePath);
}

bool LevelSession::SaveActiveLevel() noexcept
{
	try
	{
		if (!CanSaveActiveLevel())
		{
			return false;
		}

		auto description = m_gameWorld.m_state->CaptureLevelSave(m_level->Description);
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
