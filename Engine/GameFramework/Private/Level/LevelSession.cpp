#include "PCH.h"
#include "Level/LevelSession.h"
#include "Core/Public/Paths/FileSystemPaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Environment/EnvironmentVariables.h"
#include "Level/LevelAsset.h"
#include "Level/LevelRegistry.h"
#include "Level/LevelWorldProjection.h"
#include "Level/Loading/SceneLoadExecutor.h"
#include "World/GameWorld.h"

#include <utility>
#include <format>
#include <exception>
#include <system_error>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_levelSessionLogger, "GameFramework.LevelSession");

LevelSession::LevelSession(GameWorld& world, enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop) :
    m_gameWorld(world),
    m_levelRegistry(std::make_unique<LevelRegistry>(Filesystem::GetProjectPath())),
    m_loadExecutor(std::make_unique<Assets::SceneLoadExecutor>(io, cpu, parentStop))
{
	InitializeStartupLevel();
}

LevelSession::~LevelSession() noexcept = default;

void LevelSession::InitializeStartupLevel() noexcept
{
	std::string requestedName;
	Environment::TryGetVariable("SPARKLE_STARTUP_LEVEL", requestedName);
	const std::string_view startupName = requestedName.empty() ? m_levelRegistry->GetDefaultLevelName() : std::string_view(requestedName);
	LevelAsset* startupLevel = m_levelRegistry->FindLevel(startupName);
	if (!startupLevel && !requestedName.empty())
	{
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document. No level was activated.", requestedName);
		SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "Requested startup level '{}' is not registered; no level will be activated.", requestedName);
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
	return m_activeLevel != nullptr ? m_activeLevel->GetName() : std::string_view{};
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
		m_lastLoadDiagnostic = std::format("Requested level '{}' has no valid level document. The active level is unchanged.", requestedLevelName);
		return;
	}
	if (!m_bLevelChangeInProgress && m_activeLevel == requestedLevel)
	{
		return;
	}
	if (m_pendingLevelChange == requestedLevel || (m_bLevelChangeInProgress && m_loadingLevel == requestedLevel))
	{
		return;
	}
	m_pendingLevelChange = requestedLevel;
}

void LevelSession::RequestLevelReload() noexcept
{
	if (m_activeLevel && !m_bLevelChangeInProgress)
	{
		m_pendingLevelChange = m_activeLevel;
	}
}

void LevelSession::ProcessPendingLevelChange() noexcept
{
	if (m_pendingLevelChange && m_bLevelChangeInProgress)
	{
		m_loadExecutor->Cancel();
		CompleteLevelChange();
		if (m_bLevelChangeInProgress)
		{
			return;
		}
	}
	if (m_pendingLevelChange)
	{
		LevelAsset* requestedLevel = m_pendingLevelChange;
		m_pendingLevelChange = nullptr;
		StartLevelChange(*requestedLevel);
	}
	CompleteLevelChange();
}

void LevelSession::StartLevelChange(LevelAsset& requestedLevel) noexcept
{
	const std::string previousLevelName = m_activeLevel ? std::string(m_activeLevel->GetName()) : std::string{};
	const std::string requestedLevelName(requestedLevel.GetName());
	const std::uint64_t requestId = m_latestRequestId + 1;

	m_loadExecutor->Cancel();
	m_latestRequestId = requestId;
	m_loadingLevel = &requestedLevel;
	m_bLevelChangeInProgress = true;
	m_lastLoadDiagnostic.clear();

	LevelChangeStartedEventArgs startedArgs;
	startedArgs.previousLevelName = previousLevelName;
	startedArgs.requestedLevelName = requestedLevelName;
	m_levelChangeEvents.OnLevelChangeStarted.Broadcast(startedArgs);
	m_levelChangeEvents.OnLevelWillLoad.Broadcast(requestedLevelName);

	try
	{
		m_loadExecutor->Start(requestId, m_gameWorld.GetGeneration(), m_documentGeneration, requestedLevel.GetDescription());
	}
	catch (const std::exception& error)
	{
		m_lastLoadDiagnostic = error.what();
		m_loadingLevel = nullptr;
		m_bLevelChangeInProgress = false;
		SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "Failed to start loading level '{}': {}", requestedLevelName, m_lastLoadDiagnostic);
	}
}

LevelAsset& LevelSession::TakeLoadingLevel(std::uint64_t requestId) noexcept
{
	if (requestId != m_latestRequestId)
	{
		Diagnostics::Fatal(g_levelSessionLogger, __FILE__, __LINE__, "Scene-load completion does not match the active request.");
	}
	if (!m_loadingLevel)
	{
		Diagnostics::Fatal(g_levelSessionLogger, __FILE__, __LINE__, "Scene-load completion has no active level.");
	}
	LevelAsset& level = *m_loadingLevel;
	m_loadingLevel = nullptr;
	return level;
}

void LevelSession::RejectLevelLoad(LevelAsset& level, std::string diagnostic) noexcept
{
	m_lastLoadDiagnostic = std::move(diagnostic);
	m_bLevelChangeInProgress = false;
	SPDLOG_LOGGER_ERROR(g_levelSessionLogger, "Failed to load level '{}': {}", std::string(level.GetName()), m_lastLoadDiagnostic);
}

void LevelSession::ActivateLoadedLevel(LevelAsset& level, Assets::SceneLoadPackage package) noexcept
{
	LevelChangedEventArgs changedArgs;
	changedArgs.previousLevelName = GetActiveLevelName();
	changedArgs.activeLevelName = level.GetName();

	m_gameWorld.CommitSceneLoadPackage(std::move(package));
	m_gameWorld.FinalizeSceneLoadCommit();
	m_activeLevel = &level;
	m_bLevelChangeInProgress = false;
	m_lastLoadDiagnostic.clear();

	m_levelChangeEvents.OnLevelChanged.Broadcast(changedArgs);
}

void LevelSession::CompleteLevelChange() noexcept
{
	std::optional<Assets::SceneLoadCompletion> completion = m_loadExecutor->ConsumeSettled();
	if (!completion)
	{
		return;
	}

	LevelAsset& level = TakeLoadingLevel(completion->RequestId);
	if (completion->Status == Assets::SceneLoadStatus::Cancelled)
	{
		m_lastLoadDiagnostic = std::move(completion->Diagnostic);
		m_bLevelChangeInProgress = false;
		return;
	}
	if (completion->Status != Assets::SceneLoadStatus::Ready)
	{
		RejectLevelLoad(level, std::move(completion->Diagnostic));
		return;
	}
	const Assets::SceneLoadPackage& package = *completion->Package;
	const bool bStaleOwners = package.WorldGeneration != m_gameWorld.GetGeneration() || package.DocumentGeneration != m_documentGeneration;
	if (bStaleOwners)
	{
		RejectLevelLoad(level, "Scene load package was rejected because an owner generation changed.");
		return;
	}
	// A successful body can precede physical native settlement. A newer intent
	// received during that interval owns the next publication.
	if (m_pendingLevelChange)
	{
		m_lastLoadDiagnostic = "Scene load superseded by a newer level request.";
		m_bLevelChangeInProgress = false;
		return;
	}
	ActivateLoadedLevel(level, std::move(*completion->Package));
}

bool LevelSession::CanSaveActiveLevel() const
{
	constexpr bool bAuthoringProfile = SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING;
	const bool bHasSourceDocument = m_activeLevel && m_activeLevel->HasSourceDocument();
	const bool bLevelChangeRequested = m_pendingLevelChange || m_bLevelChangeInProgress;
	if (!bAuthoringProfile || !bHasSourceDocument || bLevelChangeRequested)
	{
		return false;
	}

	const auto& workspace = Filesystem::GetWorkspaceRootPath();
	std::error_code error;
	return std::filesystem::is_regular_file(workspace / "CMakeLists.txt", error) && Paths::IsUnderRoot(Filesystem::GetProjectPath(), workspace / "Projects");
}

bool LevelSession::SaveActiveLevel() noexcept
{
	try
	{
		if (!CanSaveActiveLevel())
		{
			return false;
		}

		LevelDesc description = CaptureLevelWorldState(m_activeLevel->GetDescription(), m_gameWorld.AcquireReadView());
		m_activeLevel->Save(std::move(description));
		m_lastLoadDiagnostic.clear();
		return true;
	}
	catch (const std::exception& error)
	{
		m_lastLoadDiagnostic = error.what();
		return false;
	}
}
