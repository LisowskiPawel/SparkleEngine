#include "PCH.h"
#include "World/GameWorld.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/Scene/Camera/CameraNavigation.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldMaterialVariantView.h"
#include "World/GameWorldState.h"
#include "World/Extraction/RenderFrameSubmissionExtractor.h"
#include "World/Editing/WorldEditCommandQueue.h"
#include "Level/LevelWorldProjection.h"
#include "World/Resources/LevelResources.h"
#include "World/Systems/GameWorldSystems.h"

#include <cstdint>
#include <memory>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gameWorldLogger, "GameFramework.GameWorld");

GameWorld::GameWorld(enkiTaskScheduler* frameScheduler) :
    m_frameScheduler(frameScheduler),
    m_editCommands(std::make_unique<WorldEditCommandQueue>()),
    m_renderFrameSubmissionExtractor(std::make_unique<ECS::RenderFrameSubmissionExtractor>())
{
}

GameWorld::~GameWorld() noexcept
{
	m_state.reset();
}

void GameWorld::Update(float deltaSeconds)
{
	if (!HasPublishedLevel())
	{
		return;
	}
	m_editCommands->Apply(m_generation, *m_state, m_resources->MaterialVariants);
	if (m_cameraInputIntent.SpeedStepCount != 0.0f)
	{
		m_cameraNavigationSettings.MoveSpeedMetersPerSecond = CameraNavigation::ApplySpeedSteps(
		    m_cameraNavigationSettings.MoveSpeedMetersPerSecond,
		    m_cameraInputIntent.SpeedStepCount,
		    m_cameraNavigationSettings.MinimumMoveSpeedMetersPerSecond,
		    m_cameraNavigationSettings.MaximumMoveSpeedMetersPerSecond);
	}

	const ECS::GameWorldSystemExecutionContext executionContext{
	    .Resources = *m_resources,
	    .Scheduler = m_frameScheduler,
	    .SceneIdentity = static_cast<std::uint32_t>(m_generation),
	    .Camera =
	        {
	            .Intent = m_cameraInputIntent,
	            .NavigationSettings = m_cameraNavigationSettings,
	            .DeltaSeconds = deltaSeconds,
	        },
	};

	if (!m_state->ExecuteSystems(executionContext))
	{
		Diagnostics::Fatal(g_gameWorldLogger, __FILE__, __LINE__, "World update failed.");
	}
	m_cameraInputIntent.LookDeltaX = 0.0f;
	m_cameraInputIntent.LookDeltaY = 0.0f;
	m_cameraInputIntent.SpeedStepCount = 0.0f;
}

WorldEditResult GameWorld::SubmitEdit(WorldEditCommand command, std::uint64_t expectedGeneration)
{
	if (!HasPublishedLevel())
	{
		const auto status = expectedGeneration == m_generation ? WorldEditResultStatus::Rejected : WorldEditResultStatus::Stale;
		return {.RequestId = command.RequestId, .Status = status};
	}
	return m_editCommands->Submit(std::move(command), expectedGeneration, m_generation, *m_state, m_resources->MaterialVariants);
}

void GameWorld::PublishCameraInputIntent(const CameraInputIntent& intent) noexcept
{
	m_cameraInputIntent = intent;
}

LevelDesc GameWorld::CaptureLevelSave(const LevelDesc& document)
{
	if (!m_editCommands->IsEmpty())
	{
		m_editCommands->Apply(m_generation, *m_state, m_resources->MaterialVariants);
		m_state->CommitDerivedStateAndPublish();
	}
	return CaptureLevelWorldState(document, AcquireReadView(), *m_state, *m_resources);
}

RenderFrameSubmission GameWorld::ExtractRenderFrameSubmission(std::uint64_t frameId)
{
	const bool bPublished = HasPublishedLevel();
	const WorldReadView readView = AcquireReadView();
	return m_renderFrameSubmissionExtractor->Extract(bPublished ? m_state.get() : nullptr, bPublished ? m_resources.get() : nullptr, readView, m_generation, frameId);
}

WorldReadView GameWorld::AcquireReadView() const noexcept
{
	return HasPublishedLevel() ? m_state->AcquireReadView(m_generation) : ECS::GameWorldState::AcquireEmptyReadView(m_generation);
}

WorldMaterialVariantView GameWorld::CaptureMaterialVariants() const
{
	return HasPublishedLevel() ? m_resources->MaterialVariants.CaptureView() : WorldMaterialVariantView{};
}
