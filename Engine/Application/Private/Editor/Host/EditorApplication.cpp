#include "Editor/Host/EditorApplication.h"

#include "EditorApplicationLaunch.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
  #include "Editor/ExternalCapture/ExternalCaptureUiComposition.h"
#endif
#include "Host/Application.h"
#include "Input/CameraInputIntentCollector.h"
#include "Input/InputSystem.h"
#include "Level/LevelSession.h"
#include "Renderer.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "RenderingSettings/EngineRenderingSettingsPersistence.h"
#include "Time/Timer.h"
#include "Editor/Public/UI.h"
#include "Window/Window.h"
#include "World/GameWorld.h"

#include <utility>

#include <Windows.h>

static bool RelaunchEditorProcess()
{
	const auto executable = Filesystem::GetExecutablePath();
	if (executable.empty())
	{
		return false;
	}
	std::wstring commandLine(GetCommandLineW());
	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION child{};
	const bool bLaunched = CreateProcessW(executable.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &child) != FALSE;
	if (!bLaunched)
	{
		return false;
	}
	CloseHandle(child.hThread);
	CloseHandle(child.hProcess);
	return true;
}

EditorApplication::EditorApplication() = default;

EditorApplication::~EditorApplication()
{
	m_operationStop.request_stop();
	// Settle the renderer and native diagnostics before releasing the UI and joining editor work.
	m_game.m_renderer.reset();
}

void EditorApplication::Run(EditorShaderCompileAction compileShaders)
{
	m_game.Initialize("Sparkle Editor", true);
	if (!m_game.m_renderer || m_game.m_window->ShouldClose())
	{
		return;
	}

	if (compileShaders)
	{
		m_shaderCompile.emplace(std::move(compileShaders), m_operationStop.get_token());
	}

	InitializeUi();
	Renderer& renderer = *m_game.m_renderer;
	while (m_game.BeginFrame())
	{
		UpdateViewportCapture(renderer);
		UpdateShaderCompilation(renderer);
		ReloadShadersOnRequest(renderer);

		const auto camera = UpdateViewportCamera();
		m_game.UpdateFrame({}, &camera);
		RenderEditorFrame(renderer);
	}
}

void EditorApplication::InitializeUi()
{
	m_game.m_inputSystem->BeginInputRoutingFrame(false, false);
	Renderer& renderer = *m_game.m_renderer;
	GameWorld& world = *m_game.m_gameWorld;

	EditorHostServices hostServices{
	    .GameTimer = *m_game.m_timer,
	    .Levels = m_game.m_levelSession.get(),
	    .AcquireWorldReadView = [&world] { return world.AcquireReadView(); },
	    .MaterialVariants = [&world] { return world.CaptureMaterialVariants(); },
	    .SubmitWorldEdit = [&world](WorldEditPayload payload, std::uint64_t generation) { return world.SubmitEdit(std::move(payload), generation); },
	    .SubmitRenderingSettings =
	        [&renderer](EngineRenderingSettingsState settings)
	    {
		    EngineRenderingSettingsPersistence::Write(settings);
		    renderer.SubmitRenderingSettings(std::move(settings));
	    },
	    .CaptureRenderingSettings = [&renderer] { return renderer.CaptureRenderingSettings(); },
	    .ConsoleVariables = [&renderer](CVarControlRequest request) { return renderer.ExecuteConsoleVariables(std::move(request)); },
	    .RequestRestart = [this] { Restart(); },
	    .HostWindow = *m_game.m_window,
	    .Input = *m_game.m_inputSystem};

	m_ui = std::make_unique<UI>(std::move(hostServices));
	if (m_shaderCompile)
	{
		m_ui->SetShaderCompileHandler([this](bool bGenerateSymbols) { return m_shaderCompile->Request(bGenerateSymbols); });
	}
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	m_ui->SetViewportOverlay(CreateEditorExternalCaptureOverlay(renderer));
#endif
}

void EditorApplication::UpdateViewportCapture(Renderer& renderer)
{
	if (auto status = m_viewportCapture.Update(renderer, m_operationStop.get_token()))
	{
		m_ui->AppendConsoleOutput(std::move(*status), true);
	}
}

void EditorApplication::UpdateShaderCompilation(Renderer& renderer)
{
	if (!m_shaderCompile)
	{
		return;
	}
	if (auto result = m_shaderCompile->Update(renderer))
	{
		m_ui->AppendConsoleOutput({result->Severity, std::move(result->Message)}, !result->bSucceeded);
	}
}

void EditorApplication::ReloadShadersOnRequest(Renderer& renderer)
{
	if (!m_ui->ConsumeShaderReloadRequest())
	{
		return;
	}
	try
	{
		renderer.ReloadShaders();
	}
	catch (const Diagnostics::Error& error)
	{
		m_ui->AppendConsoleOutput({ConsoleCommandSeverity::Error, error.what()}, true);
	}
}

RenderViewCameraData EditorApplication::UpdateViewportCamera()
{
	const auto& extent = m_ui->GetViewportRenderRequest().Extent;
	const float aspectRatio = extent.IsValid() ? static_cast<float>(extent.Width) / static_cast<float>(extent.Height) : 1.0f;
	const auto intent = m_game.m_cameraInput->Collect(aspectRatio);
	const float deltaSeconds = static_cast<float>(m_game.m_timer->GetDelta().count());
	return m_ui->UpdateViewportCamera(intent, deltaSeconds);
}

void EditorApplication::RenderEditorFrame(Renderer& renderer)
{
	m_ui->SetViewportPresentation(renderer.GetViewportPresentation());
	m_ui->Update();
	renderer.SubmitUiRenderPacket(m_ui->ConsumeRenderPacket());
	renderer.OnRender();

	RequestViewportCapture(renderer);
	renderer.SubmitViewportRenderRequest(m_ui->GetViewportRenderRequest());
}

void EditorApplication::RequestViewportCapture(Renderer& renderer)
{
	if (!m_ui->ConsumeViewportCaptureRequest())
	{
		return;
	}
	const auto frameId = m_game.m_timer->GetFrameCount();
	if (auto status = m_viewportCapture.Request(renderer, frameId))
	{
		m_ui->AppendConsoleOutput(std::move(*status), true);
	}
}

void EditorApplication::Restart()
{
	if (RelaunchEditorProcess())
	{
		m_game.m_window->RequestClose();
	}
	else
	{
		m_ui->AppendConsoleOutput({ConsoleCommandSeverity::Error, "Editor restart could not launch a new process."}, true);
	}
}

int RunEditorApplication(EditorShaderCompileAction compileShaders)
{
	return Application::Launch(L"Sparkle.EditorThread", "Sparkle Editor could not complete the operation", [&] { EditorApplication{}.Run(std::move(compileShaders)); });
}
