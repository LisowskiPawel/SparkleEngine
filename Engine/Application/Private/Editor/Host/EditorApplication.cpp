#include "PCH.h"
#include "Editor/Host/EditorApplication.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#if SPARKLE_APPLICATION_WITH_EXTERNAL_CAPTURE_UI
  #include "Editor/ExternalCapture/ExternalCaptureUiComposition.h"
#endif
#include "Editor/Public/UI.h"
#include "Editor/Capture/EditorViewportCaptureCoordinator.h"
#include "Editor/Shaders/EditorShaderCompileOperation.h"
#include "Game/GameApplication.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "RenderingSettings/EngineRenderingSettingsPersistence.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Input/InputSystem.h"
#include "Renderer.h"
#include "Time/Timer.h"
#include "Window/Window.h"
#include "World/GameWorld.h"

#include <utility>

EditorApplication::EditorApplication(EditorShaderCompileAction compileShaders) noexcept :
    m_compileShaders(std::move(compileShaders))
{
}

EditorApplication::~EditorApplication()
{
	Shutdown();
}

void EditorApplication::Initialize()
{
	m_game = std::make_unique<GameApplication>(GameApplicationOptions{.WindowTitle = "Sparkle Editor", .bEnableUiRenderPackets = true});
	m_game->Initialize();
	if (!m_game->m_renderer || m_game->GetWindow().ShouldClose())
	{
		return;
	}

	InitializeEditorOperations();
	InitializeUi();
#if SPARKLE_APPLICATION_WITH_EXTERNAL_CAPTURE_UI
	auto overlay = CreateEditorExternalCaptureOverlay(m_game->GetRenderer());
	m_ui->SetViewportOverlay(std::move(overlay));
#endif
}

bool EditorApplication::Tick()
{
	if (!m_ui)
	{
		return false;
	}

	switch (m_game->BeginFrame())
	{
		case GameApplicationFrameResult::Exit:
			return false;
		case GameApplicationFrameResult::SkipRender:
			return true;
		case GameApplicationFrameResult::Ready:
		default:
			break;
	}

	Renderer& renderer = m_game->GetRenderer();
	UpdateEditorOperations(renderer);
	const RenderViewCameraData camera = UpdateViewportCamera();
	m_game->UpdateEditorGame(camera);
	RenderEditorFrame(renderer);
	return true;
}

void EditorApplication::UpdateEditorOperations(Renderer& renderer)
{
	if (auto status = m_viewportCapture->Update(renderer))
	{
		m_ui->AppendConsoleOutput(std::move(*status), true);
	}

	if (m_shaderCompileOperation)
	{
		if (auto result = m_shaderCompileOperation->Update(renderer))
		{
			m_ui->AppendConsoleOutput({result->Severity, std::move(result->Message)}, !result->bSucceeded);
		}
	}

	if (m_ui->ConsumeShaderReloadRequest())
	{
		ReloadShaders(renderer);
	}
}

void EditorApplication::RenderEditorFrame(Renderer& renderer)
{
	m_ui->SetViewportPresentation(renderer.GetViewportPresentation());
	m_ui->Update();

	auto renderPacket = m_ui->ConsumeRenderPacket();
	renderer.SubmitUiRenderPacket(std::move(renderPacket));
	renderer.OnRender();

	const std::uint64_t frameId = m_game->GetTimer().GetFrameCount();
	if (m_ui->ConsumeViewportCaptureRequest())
	{
		if (auto status = m_viewportCapture->Request(renderer, frameId))
		{
			m_ui->AppendConsoleOutput(std::move(*status), true);
		}
	}
	renderer.SubmitViewportRenderRequest(m_ui->GetViewportRenderRequest());
}

void EditorApplication::Shutdown()
{
	m_operationStop.request_stop();
	if (m_game)
	{
		// GPU diagnostics must settle before operation joins share their I/O worker.
		m_game->m_renderer.reset();
	}
	if (m_viewportCapture)
	{
		m_viewportCapture->Shutdown();
	}
	if (m_shaderCompileOperation)
	{
		m_shaderCompileOperation->Shutdown();
	}
	m_ui.reset();
	m_viewportCapture.reset();
	m_shaderCompileOperation.reset();
	m_game.reset();
}

static void SaveAndSubmitRenderingSettings(Renderer& renderer, EngineRenderingSettingsState settings)
{
	EngineRenderingSettingsPersistence::Write(settings);
	renderer.SubmitRenderingSettings(std::move(settings));
}

void EditorApplication::InitializeEditorOperations()
{
	m_operationStop = std::stop_source{};
	const std::stop_token stop = m_operationStop.get_token();
	m_viewportCapture = std::make_unique<EditorViewportCaptureCoordinator>(m_game->m_ioScheduler, stop);

	if (m_compileShaders)
	{
		m_shaderCompileOperation = std::make_unique<EditorShaderCompileOperation>(m_game->m_ioScheduler, stop, std::move(m_compileShaders));
	}
}

void EditorApplication::InitializeUi()
{
	m_game->GetInputSystem().BeginInputRoutingFrame(false, false);
	Renderer& renderer = m_game->GetRenderer();
	GameWorld& world = m_game->GetWorldForEditor();

	EditorHostServices hostServices{
	    .GameTimer = m_game->GetTimer(),
	    .Levels = m_game->GetLevelSession(),
	    .AcquireWorldReadView = [&world]() { return world.AcquireReadView(); },
	    .MaterialVariants = [&world]() { return world.CaptureMaterialVariants(); },
	    .SubmitWorldEdit = [&world](WorldEditPayload payload, std::uint64_t generation) { return world.SubmitEdit(std::move(payload), generation); },
	    .SubmitRenderingSettings = [&renderer](EngineRenderingSettingsState settings) { SaveAndSubmitRenderingSettings(renderer, std::move(settings)); },
	    .CaptureRenderingSettings = [&renderer]() { return renderer.CaptureRenderingSettings(); },
	    .ConsoleVariables = [&renderer](CVarControlRequest request) { return renderer.ExecuteConsoleVariables(std::move(request)); },
	    .RequestRestart = [this]() { Restart(); },
	    .HostWindow = m_game->GetWindow(),
	    .Input = m_game->GetInputSystem()};

	m_ui = std::make_unique<UI>(std::move(hostServices));

	if (m_shaderCompileOperation)
	{
		m_ui->SetShaderCompileHandler([this](bool bGenerateSymbols) { return m_shaderCompileOperation->Request(bGenerateSymbols); });
	}
}

void EditorApplication::Restart()
{
	if (Process::RelaunchCurrentProcess())
	{
		m_game->GetWindow().RequestClose();
	}
	else
	{
		m_ui->AppendConsoleOutput({ConsoleCommandSeverity::Error, "Editor restart could not launch a new process."}, true);
	}
}

RenderViewCameraData EditorApplication::UpdateViewportCamera()
{
	const ViewportRenderRequest& viewportRequest = m_ui->GetViewportRenderRequest();
	const RenderViewportExtent& extent = viewportRequest.Extent;
	const float aspectRatio = extent.IsValid() ? static_cast<float>(extent.Width) / static_cast<float>(extent.Height) : 1.0f;
	const CameraInputIntent cameraIntent = m_game->CollectCameraInputIntent(aspectRatio);
	const Timer& timer = m_game->GetTimer();
	const float deltaSeconds = static_cast<float>(timer.GetDelta(TimeDomain::Scaled, TimeUnit::Seconds));
	const RenderViewCameraData renderCamera = m_ui->UpdateViewportCamera(cameraIntent, deltaSeconds);
	return renderCamera;
}

void EditorApplication::ReloadShaders(Renderer& renderer)
{
	try
	{
		renderer.ReloadShaders();
	}
	catch (const Diagnostics::Error& error)
	{
		m_ui->AppendConsoleOutput({ConsoleCommandSeverity::Error, error.what()}, true);
	}
}
