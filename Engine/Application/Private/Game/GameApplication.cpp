#include "Game/GameApplication.h"

#include "GameApplicationLaunch.h"
#include "Host/Application.h"
#include "Core/Public/Process/ProcessReadiness.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Input/CameraInputIntentCollector.h"
#include "Input/InputSystem.h"
#include "Level/LevelSession.h"
#include "Renderer.h"
#include "Startup/ApplicationGraphicsLaunch.h"
#include "Time/Timer.h"
#include "Window/Window.h"
#include "World/GameWorld.h"

#include <TaskScheduler.h>
#include <utility>

GameApplication::GameApplication() = default;

GameApplication::~GameApplication()
{
	m_renderer.reset();
	m_stop.request_stop();
	m_levelSession.reset();
	m_cameraInput.reset();
	m_gameWorld.reset();
	ShutdownExecution();
}

void GameApplication::Initialize(const char* windowTitle, bool bUiRenderPackets)
{
	InitializeExecution();
	m_timer = std::make_unique<Timer>();
	m_window = std::make_unique<Window>(windowTitle);
	m_inputSystem = std::make_unique<InputSystem>();
	m_inputSystem->SubscribeToWindow(*m_window);
	m_cameraInput = std::make_unique<CameraInputIntentCollector>(*m_inputSystem);

	m_gameWorld = std::make_unique<GameWorld>(m_frameScheduler.get());
	m_levelSession = std::make_unique<LevelSession>(*m_gameWorld, m_ioScheduler.get(), m_backgroundScheduler.get(), m_stop.get_token());
	m_levelSession->OnLevelChanged().Add(Process::SignalParentReadiness);

	const RendererExecutionConfig execution{
		.bEnableUiRenderPackets = bUiRenderPackets, .FrameScheduler = m_frameScheduler.get(), .IoScheduler = m_ioScheduler.get(), .BackgroundScheduler = m_backgroundScheduler.get()
	};

	m_renderer = Renderer::Create(*m_timer, *m_window, ResolveApplicationGraphicsLaunch(), execution);
}

bool GameApplication::BeginFrame()
{
	while (m_renderer)
	{
		m_window->PollEvents();
		m_inputSystem->ProcessDeferredEvents();
		m_timer->Tick();

		if (m_window->ShouldClose())
		{
			break;
		}
		if (m_window->IsMinimized() || !m_window->HasValidSize())
		{
			m_window->WaitForEvent();
			continue;
		}

		m_levelSession->ProcessPendingLevelChange();
		return true;
	}
	return false;
}

void GameApplication::UpdateFrame(const CameraInputIntent& cameraIntent, const RenderViewCameraData* renderCamera)
{
	const std::uint64_t frameId = m_timer->GetFrameCount();
	m_renderer->BeginSimulationFrame(frameId);
	const float deltaSeconds = static_cast<float>(m_timer->GetDelta().count());
	m_gameWorld->Update(deltaSeconds, cameraIntent);
	m_renderer->EndSimulationFrame(frameId);

	auto submission = m_gameWorld->ExtractRenderFrameSubmission(frameId);
	if (renderCamera)
	{
		submission.Camera = *renderCamera;
	}
	m_renderer->SubmitRenderFrame(std::move(submission));
}

void GameApplication::Run()
{
	Initialize("Sparkle Game", false);
	while (BeginFrame())
	{
		const auto cameraIntent = m_cameraInput->Collect();
		UpdateFrame(cameraIntent);
		m_renderer->OnRender();
	}
}

int RunGameApplication()
{
	return Application::Launch(L"Sparkle.GameThread", "Sparkle Game could not complete the operation", [] { GameApplication{}.Run(); });
}
