#include "PCH.h"
#include "Game/GameApplication.h"

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"
#endif
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "Input/CameraInputIntentCollector.h"
#include "Input/InputSystem.h"
#include "Level/LevelSession.h"
#include "Renderer.h"
#include "Startup/ApplicationGraphicsLaunch.h"
#include "Time/Timer.h"
#include "Window/Window.h"
#include "World/GameWorld.h"

#include <cstdint>
#include <memory>
#include <utility>

GameApplication::GameApplication() = default;

GameApplication::GameApplication(GameApplicationOptions options) noexcept :
    m_options(std::move(options))
{
}

GameApplication::~GameApplication()
{
	Shutdown();
}

Timer& GameApplication::GetTimer() noexcept
{
	return *m_timer;
}

Window& GameApplication::GetWindow() noexcept
{
	return *m_window;
}

InputSystem& GameApplication::GetInputSystem() noexcept
{
	return *m_inputSystem;
}

GameWorld& GameApplication::GetWorldForEditor() noexcept
{
	return *m_gameWorld;
}

LevelSession* GameApplication::GetLevelSession() const noexcept
{
	return m_levelSession.get();
}

Renderer& GameApplication::GetRenderer() noexcept
{
	return *m_renderer;
}

void GameApplication::Initialize()
{
	InitializeExecution();
	InitializeHost();
	InitializeInput();
	InitializeGameWorld();
	InitializeRenderer();
}

GameApplicationFrameResult GameApplication::BeginFrame()
{
	if (!m_renderer)
	{
		return GameApplicationFrameResult::Exit;
	}

	m_inputSystem->BeginFrame();
	m_window->PollEvents();
	m_inputSystem->ProcessDeferredEvents();
	m_timer->Tick();

	if (m_window->ShouldClose())
	{
		return GameApplicationFrameResult::Exit;
	}

	if (m_window->IsMinimized() || !m_window->HasValidSize())
	{
		m_window->WaitForEvent();
		return GameApplicationFrameResult::SkipRender;
	}

	if (m_levelSession)
	{
		m_levelSession->ProcessPendingLevelChange();
	}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	ReportReadiness();
#endif
	return GameApplicationFrameResult::Ready;
}

bool GameApplication::Tick()
{
	switch (BeginFrame())
	{
		case GameApplicationFrameResult::Exit:
			return false;
		case GameApplicationFrameResult::SkipRender:
			return true;
		case GameApplicationFrameResult::Ready:
		default:
			break;
	}

	UpdateGame();
	m_renderer->OnRender();
	return true;
}

void GameApplication::Shutdown()
{
	m_renderer.reset();
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrashSink.reset();
#endif
	m_stop.request_stop();
	m_levelSession.reset();
	m_cameraInputIntentCollector.reset();
	m_gameWorld.reset();
	ShutdownExecution();
	m_inputSystem.reset();
	m_window.reset();
	m_timer.reset();
}

void GameApplication::InitializeHost()
{
	m_timer = std::make_unique<Timer>();
	m_window = std::make_unique<Window>(m_options.WindowTitle);
}

void GameApplication::InitializeInput()
{
	m_inputSystem = std::make_unique<InputSystem>();
	m_inputSystem->SubscribeToWindow(*m_window);
}

void GameApplication::InitializeGameWorld()
{
	m_gameWorld = std::make_unique<GameWorld>(m_frameScheduler);
	m_cameraInputIntentCollector = std::make_unique<CameraInputIntentCollector>(*m_inputSystem, *m_window);

	m_levelSession = std::make_unique<LevelSession>(*m_gameWorld, m_ioScheduler, m_backgroundScheduler, m_stop.get_token());
	m_levelSession->OnLevelChanged().Add([this](std::string_view level) { SignalLevelReadiness(level); });
}

void GameApplication::InitializeRenderer()
{
	const RendererExecutionConfig execution{
	    .bEnableUiRenderPackets = m_options.bEnableUiRenderPackets,
	    .FrameScheduler = m_frameScheduler,
	    .IoScheduler = m_ioScheduler,
	    .BackgroundScheduler = m_backgroundScheduler,
	};

	RendererGraphicsLaunch graphics = ResolveApplicationGraphicsLaunch();
	try
	{
		PrepareGpuCrashDiagnostics(graphics);
		m_renderer = Renderer::Create(*m_timer, *m_window, graphics, execution);
	}
	catch (...)
	{
		AbortGpuCrashDiagnostics();
		throw;
	}
}

void GameApplication::UpdateGame()
{
	const CameraInputIntent cameraIntent = m_cameraInputIntentCollector->Collect();
	UpdateGameFrame(&cameraIntent, nullptr);
}

CameraInputIntent GameApplication::CollectCameraInputIntent(float aspectRatio) noexcept
{
	return m_cameraInputIntentCollector != nullptr ? m_cameraInputIntentCollector->Collect(aspectRatio) : CameraInputIntent{};
}

void GameApplication::UpdateEditorGame(const RenderViewCameraData& renderCamera)
{
	UpdateGameFrame(nullptr, &renderCamera);
}

void GameApplication::UpdateGameFrame(const CameraInputIntent* worldCameraIntent, const RenderViewCameraData* renderCameraOverride)
{
	const std::uint64_t frameId = m_timer->GetFrameCount();
	m_renderer->BeginSimulationFrame(frameId);
	m_gameWorld->PublishCameraInputIntent(worldCameraIntent != nullptr ? *worldCameraIntent : CameraInputIntent{});

	const float deltaSeconds = static_cast<float>(m_timer->GetDelta(TimeDomain::Scaled, TimeUnit::Seconds));
	m_gameWorld->Update(deltaSeconds);

	m_renderer->EndSimulationFrame(frameId);
	SubmitRenderFrame(frameId, renderCameraOverride);
}

void GameApplication::SubmitRenderFrame(std::uint64_t frameId, const RenderViewCameraData* renderCameraOverride)
{
	RenderFrameSubmission submission = m_gameWorld->ExtractRenderFrameSubmission(frameId);
	if (renderCameraOverride != nullptr)
	{
		submission.View.Camera = *renderCameraOverride;
	}

	m_renderer->SubmitRenderFrame(std::move(submission));
}
