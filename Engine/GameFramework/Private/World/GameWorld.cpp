#include "World/GameWorld.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "World/GameWorldState.h"
#include "World/Extraction/RenderFrameSubmissionExtractor.h"

#include <memory>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gameWorldLogger, "GameFramework.GameWorld");

GameWorld::GameWorld(enki::TaskScheduler* frameScheduler) :
    m_frameScheduler(frameScheduler),
    m_renderFrameSubmissionExtractor(std::make_unique<ECS::RenderFrameSubmissionExtractor>())
{
}

GameWorld::~GameWorld() noexcept = default;

void GameWorld::Update(float deltaSeconds, const CameraInputIntent& cameraIntent)
{
	if (!m_state)
	{
		return;
	}
	CameraNavigation::ApplySpeedSteps(m_cameraNavigationSettings, cameraIntent.SpeedStepCount);

	if (!m_state->ExecuteSystems(m_frameScheduler, cameraIntent, m_cameraNavigationSettings, deltaSeconds))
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
	return m_state ? m_state->AcquireReadView(m_generation) : ECS::GameWorldState::AcquireEmptyReadView(m_generation);
}
