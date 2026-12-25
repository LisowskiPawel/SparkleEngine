// Runs the editor frame loop and connects the editor UI to the world, the renderer and the editor's background jobs.

#include "Editor/EditorApplication.h"

#include "Core/Public/Paths/ExecutablePaths.h"
#include "Editor/ViewportCaptureFile.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "Host/ApplicationLaunch.h"
#include "Host/EngineLoop.h"
#include "Host/UserConsoleVariables.h"
#include "Renderer/Public/Renderer.h"
#include "Renderer/Public/RendererGraphicsLaunch.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include <exception>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <utility>

#include <Windows.h>

static bool RelaunchEditorProcess()
{
	const std::filesystem::path executable = Filesystem::GetExecutablePath();
	std::wstring commandLine(GetCommandLineW());
	STARTUPINFOW startup{.cb = sizeof(STARTUPINFOW)};
	PROCESS_INFORMATION child{};
	const bool bLaunched = CreateProcessW(executable.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &child) != FALSE;
	if (bLaunched)
	{
		CloseHandle(child.hThread);
		CloseHandle(child.hProcess);
	}
	return bLaunched;
}

EditorApplication::EditorApplication(EngineLoop& engine, EditorShaderCompileAction compileShaders) :
	m_engine(engine),
	m_compileShaders(std::move(compileShaders)),
	m_ui(BindHostServices())
{
	// The UI routes input from its first drawn frame on; until then nothing blocks or captures it.
	m_engine.GetInput().BeginInputRoutingFrame(false, false);
}

void EditorApplication::Run()
{
	while (m_engine.BeginFrame())
	{
		PublishJobResults();
		if (m_ui.ConsumeShaderReloadRequest())
		{
			ReloadShaders();
		}

		const float deltaSeconds = m_engine.GetDeltaSeconds();
		const RenderViewCameraData viewCamera = m_ui.UpdateViewportCamera(deltaSeconds);
		m_engine.Simulate(&viewCamera);

		RenderFrame();
	}
}

EditorHostServices EditorApplication::BindHostServices()
{
	GameWorld& world = m_engine.GetWorld();

	EditorHostServices services{
		.Levels = m_engine.GetLevels(),
		.AcquireWorldReadView = [&world] { return world.AcquireReadView(); },
		.SubmitWorldEdit = [&world](WorldEditPayload payload, std::uint64_t generation) { return world.SubmitEdit(std::move(payload), generation); },
		.ConsoleVariables = [this](CVarControlRequest request) { return ExecuteConsoleVariables(std::move(request)); },
		.RequestRestart = [this] { Restart(); },
		#if SPARKLE_WITH_EXTERNAL_CAPTURE
		.ExternalCapture{
			.Observe = [this] { return m_engine.GetRenderer().ObserveExternalCapture(); },
			.Request = [this](std::uint64_t generation) { m_engine.GetRenderer().RequestExternalCapture(generation); }
		},
		#endif
		.HostWindow = m_engine.GetWindow(),
		.Input = m_engine.GetInput()
	};

	if (m_compileShaders)
	{
		services.CompileShaders = [this](bool bGenerateSymbols) { return StartShaderCompile(bGenerateSymbols); };
	}
	return services;
}

void EditorApplication::PublishJobResults()
{
	if (std::optional<ConsoleOutputRecord> capture = m_viewportCapture.TakeResult())
	{
		m_ui.AppendConsoleOutput(std::move(*capture), true);
	}

	std::optional<ConsoleOutputRecord> compile = m_shaderCompile.TakeResult();
	if (!compile)
	{
		return;
	}
	if (compile->IsError())
	{
		m_ui.AppendConsoleOutput(std::move(*compile), true);
	}
	else if (ReloadShaders())
	{
		compile->Text += " Cooked shaders reloaded.";
		m_ui.AppendConsoleOutput(std::move(*compile));
	}
}

void EditorApplication::RenderFrame()
{
	Renderer& renderer = m_engine.GetRenderer();
	const ViewportPresentationSnapshot presentation = renderer.GetViewportPresentation();
	EditorFrame frame = m_ui.BuildFrame(presentation);

	renderer.SubmitUiRenderPacket(std::move(frame.Ui));
	m_engine.Render();

	if (frame.bCaptureViewport)
	{
		StartViewportCapture();
	}
	renderer.SubmitViewportRenderRequest(frame.Viewport);
}

CVarControlResult EditorApplication::ExecuteConsoleVariables(CVarControlRequest request)
{
	const bool bSet = request.Operation == CVarControlOperation::Set;
	CVarControlResult result = m_engine.GetRenderer().ExecuteConsoleVariables(std::move(request));

	// Console variables are the settings: every accepted edit is saved, so the next launch starts from it.
	if (bSet && result.Error.empty())
	{
		const std::string saveError = SaveUserConsoleVariables();
		if (!saveError.empty())
		{
			result.Error = "Settings were not saved: " + saveError;
		}
	}
	return result;
}

ConsoleOutputRecord EditorApplication::StartShaderCompile(bool bGenerateSymbols)
{
	if (m_shaderCompile.IsRunning())
	{
		return ConsoleOutputRecord::Error("Shader compilation is already running.");
	}

	try
	{
		const std::stop_token stop = m_shaderCompile.GetStopToken();
		std::future<ConsoleOutputRecord> result = std::async(std::launch::async, std::cref(m_compileShaders), bGenerateSymbols, stop);
		m_shaderCompile.Track(std::move(result));
		return ConsoleOutputRecord::Success();
	}
	catch (const std::exception& error)
	{
		return ConsoleOutputRecord::Error(error.what());
	}
}

void EditorApplication::StartViewportCapture()
{
	if (m_viewportCapture.IsRunning())
	{
		m_ui.AppendConsoleOutput(ConsoleOutputRecord::Error("Viewport capture is already in progress."), true);
		return;
	}

	try
	{
		std::future<RhiCaptureReadback> readback = m_engine.GetRenderer().RequestViewportCapture();
		const std::stop_token stop = m_viewportCapture.GetStopToken();
		auto writeFile = [readback = std::move(readback), stop]() mutable { return WriteViewportCaptureFile(readback.get(), stop); };

		std::future<ConsoleOutputRecord> result = std::async(std::launch::async, std::move(writeFile));
		m_viewportCapture.Track(std::move(result));
	}
	catch (const std::exception& error)
	{
		m_ui.AppendConsoleOutput(ConsoleOutputRecord::Error(error.what()), true);
	}
}

bool EditorApplication::ReloadShaders()
{
	try
	{
		m_engine.GetRenderer().ReloadShaders();
		return true;
	}
	catch (const std::exception& error)
	{
		m_ui.AppendConsoleOutput(ConsoleOutputRecord::Error(error.what()), true);
		return false;
	}
}

void EditorApplication::Restart()
{
	if (RelaunchEditorProcess())
	{
		m_engine.GetWindow().RequestClose();
	}
	else
	{
		m_ui.AppendConsoleOutput(ConsoleOutputRecord::Error("Editor restart could not launch a new process."), true);
	}
}

int RunEditorApplication(EditorShaderCompileAction compileShaders)
{
	const ApplicationRun runEditor = [&compileShaders](const RendererGraphicsLaunch& graphics)
	{
		EngineLoop engine("Sparkle Editor", graphics, true);
		if (!engine.IsRunning())
		{
			return;
		}

		EditorApplication editor(engine, std::move(compileShaders));
		editor.Run();
	};
	return LaunchApplication(L"Sparkle.EditorThread", "Sparkle Editor could not complete the operation", runEditor);
}
