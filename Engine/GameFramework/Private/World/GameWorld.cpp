#include "World/GameWorld.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldMaterialVariantView.h"
#include "World/GameWorldState.h"
#include "World/Extraction/RenderFrameSubmissionExtractor.h"
#include "Level/LevelWorldProjection.h"
#include "World/Resources/LevelResources.h"

#include <memory>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gameWorldLogger, "GameFramework.GameWorld");

GameWorld::GameWorld(enkiTaskScheduler* frameScheduler) :
	m_frameScheduler(frameScheduler),
	m_renderFrameSubmissionExtractor(std::make_unique<ECS::RenderFrameSubmissionExtractor>())
{
}

GameWorld::~GameWorld() noexcept = default;

void GameWorld::Update(float deltaSeconds, const CameraInputIntent& cameraIntent)
{
	if (!HasPublishedLevel())
	{
		return;
	}
	if (cameraIntent.SpeedStepCount != 0.0f)
	{
		m_cameraNavigationSettings.MoveSpeedMetersPerSecond = CameraNavigation::ApplySpeedSteps(
			m_cameraNavigationSettings.MoveSpeedMetersPerSecond,
			cameraIntent.SpeedStepCount,
			m_cameraNavigationSettings.MinimumMoveSpeedMetersPerSecond,
			m_cameraNavigationSettings.MaximumMoveSpeedMetersPerSecond);
	}

	if (!m_state->ExecuteSystems(m_frameScheduler, static_cast<std::uint32_t>(m_generation), cameraIntent, m_cameraNavigationSettings, deltaSeconds))
	{
		Diagnostics::Fatal(g_gameWorldLogger, __FILE__, __LINE__, "World update failed.");
	}
}

LevelDesc GameWorld::CaptureLevelSave(const LevelDesc& document)
{
	m_state->PublishReadView();
	return CaptureLevelWorldState(document, AcquireReadView(), *m_state, m_state->m_resources);
}

RenderFrameSubmission GameWorld::ExtractRenderFrameSubmission(std::uint64_t frameId)
{
	const bool bPublished = HasPublishedLevel();
	const WorldReadView readView = AcquireReadView();
	return m_renderFrameSubmissionExtractor->Extract(bPublished ? m_state.get() : nullptr, readView, m_generation, frameId);
}

WorldReadView GameWorld::AcquireReadView() const noexcept
{
	return HasPublishedLevel() ? m_state->AcquireReadView(m_generation) : ECS::GameWorldState::AcquireEmptyReadView(m_generation);
}

WorldMaterialVariantView GameWorld::CaptureMaterialVariants() const
{
	return HasPublishedLevel() ? m_state->m_resources.MaterialVariants.CaptureView() : WorldMaterialVariantView{};
}
