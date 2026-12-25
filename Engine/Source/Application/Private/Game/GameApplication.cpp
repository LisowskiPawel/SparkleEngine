#include "Game/GameApplication.h"

#include "Host/Application.h"
#include "Core/Public/Process/ProcessReadiness.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/Level/LevelSession.h"
#include "Renderer/Public/Renderer.h"
#include "Renderer/Public/RendererGraphicsLaunch.h"
#include "GameFramework/Public/World/GameWorld.h"

#include <TaskScheduler.h>
#include <stop_token>
#include <utility>

GameApplication::GameApplication(const char* windowTitle) :
	m_window(windowTitle)
{
	InitializeExecution();
	m_inputSystem.SubscribeToWindow(m_window);

	m_gameWorld = std::make_unique<GameWorld>(m_frameScheduler.get());
	m_levelSession = std::make_unique<LevelSession>(*m_gameWorld, m_ioScheduler.get(), m_backgroundScheduler.get(), std::stop_token{});
	m_levelSession->OnLevelChanged().Add(Process::SignalParentReadiness);
}

GameApplication::~GameApplication() = default;

std::unique_ptr<Renderer> GameApplication::CreateRenderer(RendererGraphicsLaunch graphics, bool bUiRenderPackets)
{
	const RendererExecutionConfig execution{
		.bEnableUiRenderPackets = bUiRenderPackets,
		.FrameScheduler = m_frameScheduler.get(),
		.IoScheduler = m_ioScheduler.get(),
		.BackgroundScheduler = m_backgroundScheduler.get()
	};

	return Renderer::Create(m_window, graphics, execution);
}

bool GameApplication::BeginFrame()
{
	for (;;)
	{
		m_window.PollEvents();
		m_inputSystem.ProcessDeferredEvents();
		const auto now = std::chrono::steady_clock::now();
		m_frameDelta = now - std::exchange(m_lastFrameTime, now);
		++m_frameId;

		if (m_window.ShouldClose())
		{
			return false;
		}
		const bool bDrawable = !m_window.IsMinimized() && m_window.HasValidSize();
		if (!bDrawable)
		{
			m_window.WaitForEvent();
			continue;
		}

		m_levelSession->ProcessPendingLevelChange();
		return true;
	}
}

void GameApplication::UpdateFrame(Renderer& renderer, const CameraInputIntent& cameraIntent, const RenderViewCameraData* renderCamera)
{
	renderer.BeginSimulationFrame(m_frameId);
	const float deltaSeconds = static_cast<float>(m_frameDelta.count());
	m_gameWorld->Update(deltaSeconds, cameraIntent);
	renderer.EndSimulationFrame(m_frameId);

	auto submission = m_gameWorld->ExtractRenderFrameSubmission(m_frameId);
	if (renderCamera)
	{
		submission.Camera = *renderCamera;
	}
	renderer.SubmitRenderFrame(std::move(submission), m_frameDelta);
}

int RunGameApplication()
{
	return Application::Launch(
		L"Sparkle.GameThread",
		"Sparkle Game could not complete the operation",
		[](RendererGraphicsLaunch graphics)
		{
			GameApplication game("Sparkle Game");
			auto renderer = game.CreateRenderer(graphics, false);
			while (renderer && game.BeginFrame())
			{
				const CameraInputIntent cameraIntent = game.m_cameraInput.Collect();
				game.UpdateFrame(*renderer, cameraIntent);
				renderer->OnRender();
			}
		});
}
