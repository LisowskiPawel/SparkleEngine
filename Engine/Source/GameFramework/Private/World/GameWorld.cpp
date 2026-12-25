// The game world: its per-frame update and the views other systems read it through.

#include "GameFramework/Public/World/GameWorld.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/Scene/Camera/CameraInput.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "World/GameWorldState.h"
#include "World/RenderFrameSubmissionExtractor.h"

#include <memory>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gameWorldLogger, "GameFramework.GameWorld");

GameWorld::GameWorld(const TaskLanes& tasks) :
	m_tasks(tasks),
	m_renderFrameSubmissionExtractor(std::make_unique<ECS::RenderFrameSubmissionExtractor>())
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
	if (!m_state)
	{
		return;
	}

	CameraNavigation::ApplySpeedSteps(m_cameraNavigationSettings, cameraIntent.SpeedStepCount);

	enki::TaskScheduler* frameScheduler = m_tasks.GetFrameCritical();
	if (!m_state->ExecuteSystems(frameScheduler, cameraIntent, m_cameraNavigationSettings, deltaSeconds))
	{
		Diagnostics::Fatal(g_gameWorldLogger, __FILE__, __LINE__, "World update failed.");
	}
}

RenderFrameSubmission GameWorld::ExtractRenderFrameSubmission(std::uint64_t frameId)
{
	return m_renderFrameSubmissionExtractor->Extract(m_state.get(), m_generation, frameId);
}

WorldReadView GameWorld::AcquireReadView() const
{
	return m_state ? m_state->AcquireReadView(m_generation) : WorldReadView({}, m_generation);
}
