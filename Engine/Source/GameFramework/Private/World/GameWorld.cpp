// The simulated world: owns the loaded level's entities, updates them each frame and extracts what the renderer draws.

#include "GameFramework/Public/World/GameWorld.h"

#include "Assets/Public/Level/LevelDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Camera/CameraInput.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "World/GameWorldState.h"

#include <limits>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gameWorldLogger, "GameFramework.GameWorld");

GameWorld::GameWorld(const TaskLanes& tasks) :
	m_tasks(tasks)
{
}

GameWorld::~GameWorld() noexcept = default;

void GameWorld::BindCameraInput(InputSystem& inputSystem)
{
	m_cameraInput = std::make_unique<CameraInput>(inputSystem);
}

void GameWorld::Update(float deltaSeconds)
{
	const CameraInputIntent cameraIntent = m_cameraInput ? m_cameraInput->Collect() : CameraInputIntent{};
	const bool bHasState = static_cast<bool>(m_state);
	if (!bHasState)
	{
		return;
	}

	CameraNavigation::ApplySpeedSteps(m_cameraNavigationSettings, cameraIntent.SpeedStepCount);
	enki::TaskScheduler* frameLane = m_tasks.GetFrameCritical();
	const bool bUpdate = m_state->Update(frameLane, cameraIntent, m_cameraNavigationSettings, deltaSeconds);
	if (!bUpdate)
	{
		Diagnostics::Fatal(g_gameWorldLogger, __FILE__, __LINE__, "World update failed.");
	}
}

RenderFrameSubmission GameWorld::ExtractRenderFrameSubmission(std::uint64_t frameId)
{
	RenderFrameSubmission submission{.FrameId = frameId};
	RenderSceneDelta& delta = submission.Scene.Structural;
	delta.SceneGeneration = m_generation;
	delta.bResetScene = m_renderedGeneration != m_generation;
	const bool bHasState = static_cast<bool>(m_state);
	if (bHasState)
	{
		m_state->ExtractRenderFrame(submission);
	}
	else if (delta.bResetScene)
	{
		// A retired level leaves the renderer an empty scene.
		delta.Materials.emplace();
		delta.bSkyChanged = true;
	}
	m_renderedGeneration = m_generation;
	return submission;
}

WorldReadView GameWorld::AcquireReadView() const
{
	const auto acquireReadView = m_state ? m_state->AcquireReadView(m_generation) : WorldReadView({}, m_generation);
	return acquireReadView;
}

WorldEditResult GameWorld::SubmitEdit(WorldEditPayload payload, std::uint64_t expectedGeneration)
{
	const bool bExpectedGenerationDiffers = expectedGeneration != m_generation;
	if (bExpectedGenerationDiffers)
	{
		WorldEditResult submitEdit = {.Message = "The editor selection belongs to an older level."};
		return submitEdit;
	}
	const bool bHasState = static_cast<bool>(m_state);
	if (!bHasState)
	{
		WorldEditResult resolvedSubmitEdit = {.Message = "No level is available for editing."};
		return resolvedSubmitEdit;
	}
	const bool bApplyEdit = m_state->ApplyEdit(std::move(payload));
	if (!bApplyEdit)
	{
		WorldEditResult resolvedSubmitEdit2 = {.Message = "The semantic edit target or value is unavailable."};
		return resolvedSubmitEdit2;
	}
	WorldEditResult resolvedSubmitEdit3 = {.bAccepted = true};
	return resolvedSubmitEdit3;
}

void GameWorld::RetireLevel() noexcept
{
	const bool bHasState = static_cast<bool>(m_state);
	if (bHasState)
	{
		++m_generation;
		m_state.reset();
	}
}

// A level's identity is the generation the world takes when that level is installed.
std::uint32_t GameWorld::GetNextLevelIdentity() const
{
	const bool bGenerationAtOrAboveLimit = m_generation >= (std::numeric_limits<std::uint32_t>::max)();
	if (bGenerationAtOrAboveLimit)
	{
		throw Diagnostics::Error("Level identity exceeds the render handle range.");
	}
	const std::uint32_t nextLevelIdentity = static_cast<std::uint32_t>(m_generation + 1);
	return nextLevelIdentity;
}

void GameWorld::InstallLevel(std::unique_ptr<GameWorldState> state)
{
	const std::uint32_t identity = GetNextLevelIdentity();
	enki::TaskScheduler* frameLane = m_tasks.GetFrameCritical();
	const bool bUpdate = state->Update(frameLane, {}, m_cameraNavigationSettings, 0.0f);
	if (!bUpdate)
	{
		throw Diagnostics::Error("The world could not prepare the level for simulation.");
	}
	m_state = std::move(state);
	m_generation = identity;
}

LevelDesc GameWorld::CaptureLevelSave(const LevelDesc& document) const
{
	auto captureLevelSave = m_state->CaptureLevelSave(document);
	return captureLevelSave;
}
