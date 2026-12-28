// The editor product: the editor UI running over the engine loop, with the background jobs that UI starts.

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
	auto* const executableText = executable.c_str();
	auto* const commandLineData = commandLine.data();
	const bool bLaunched = CreateProcessW(executableText, commandLineData, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &child) != FALSE;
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
	m_ui(CreateUi())
{
	// The UI routes input from its first drawn frame on; until then nothing blocks or captures it.
	m_engine.GetInput().BeginInputRoutingFrame(false, false);
}

void EditorApplication::Run()
{
	while (m_engine.BeginFrame())
	{
		ReportFinishedJobs();
		SimulateFrame();
		RenderFrame();
	}
}

EditorUi EditorApplication::CreateUi()
{
	EditorHostActions actions{
		.ConsoleVariables =
			[this](ConsoleVariableControlRequest request)
		{
			auto result = ExecuteConsoleVariables(std::move(request));
			return result;
		},
		.RequestRestart = [this] { Restart(); }};

	const bool bHasCompileShaders = static_cast<bool>(m_compileShaders);
	if (bHasCompileShaders)
	{
		actions.CompileShaders = [this](bool bGenerateSymbols)
		{
			auto result = StartShaderCompile(bGenerateSymbols);
			return result;
		};
	}

	Window& window = m_engine.GetWindow();
	InputSystem& input = m_engine.GetInput();
	GameWorld& world = m_engine.GetWorld();
	LevelSession& levels = m_engine.GetLevels();
	Renderer& renderer = m_engine.GetRenderer();
	return EditorUi(window, input, world, levels, renderer, std::move(actions));
}

void EditorApplication::ReportFinishedJobs()
{
	{
		std::optional<ConsoleOutputRecord> capture = m_viewportCapture.TakeResult();
		const bool bHasCapture = static_cast<bool>(capture);
		if (bHasCapture)
		{
			m_ui.AppendConsoleOutput(std::move(*capture), true);
		}
	}

	std::optional<ConsoleOutputRecord> compile = m_shaderCompile.TakeResult();
	const bool bHasCompile = static_cast<bool>(compile);
	if (!bHasCompile)
	{
		return;
	}

	if (compile->bError)
	{
		m_ui.AppendConsoleOutput(std::move(*compile), true);
	}
	else
	{
		const bool bReloadShaders = ReloadShaders();
		if (bReloadShaders)
		{
			compile->Text += " Cooked shaders reloaded.";
			m_ui.AppendConsoleOutput(std::move(*compile));
		}
	}
}

// The editor looks through its own viewport camera, not the level's.
void EditorApplication::SimulateFrame()
{
	const float deltaSeconds = m_engine.GetDeltaSeconds();
	const RenderViewCameraData viewCamera = m_ui.UpdateViewportCamera(deltaSeconds);
	m_engine.Simulate(&viewCamera);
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

	if (frame.bReloadShaders)
	{
		ReloadShaders();
	}
}

ConsoleVariableControlResult EditorApplication::ExecuteConsoleVariables(ConsoleVariableControlRequest request)
{
	const bool bSet = request.Operation == ConsoleVariableControlOperation::Set;
	ConsoleVariableControlResult result = m_engine.GetRenderer().ExecuteConsoleVariables(std::move(request));

	// Console variables are the settings: every accepted edit is saved, so the next launch starts from it.
	const bool bSettingApplied = bSet && result.Error.empty();
	if (bSettingApplied)
	{
		const std::string saveError = SaveUserConsoleVariables(result.Values);
		const bool bSaveErrorEmpty = saveError.empty();
		if (!bSaveErrorEmpty)
		{
			result.Error = "Settings were not saved: " + saveError;
		}
	}

	return result;
}

ConsoleOutputRecord EditorApplication::StartShaderCompile(bool bGenerateSymbols)
{
	const bool bIsRunning = m_shaderCompile.IsRunning();
	if (bIsRunning)
	{
		auto startShaderCompile = ConsoleOutputRecord::Error("Shader compilation is already running.");
		return startShaderCompile;
	}

	try
	{
		const std::stop_token stop = m_shaderCompile.GetStopToken();
		std::future<ConsoleOutputRecord> result = std::async(std::launch::async, std::cref(m_compileShaders), bGenerateSymbols, stop);
		m_shaderCompile.Track(std::move(result));

		auto startShaderCompile = ConsoleOutputRecord::Success();
		return startShaderCompile;
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		auto startShaderCompile = ConsoleOutputRecord::Error(reason);
		return startShaderCompile;
	}
}

void EditorApplication::StartViewportCapture()
{
	const bool bIsRunning = m_viewportCapture.IsRunning();
	if (bIsRunning)
	{
		auto captureError = ConsoleOutputRecord::Error("Viewport capture is already in progress.");
		m_ui.AppendConsoleOutput(std::move(captureError), true);
		return;
	}

	try
	{
		std::future<RhiTextureReadbackResult> readback = m_engine.GetRenderer().RequestViewportCapture();
		const std::stop_token stop = m_viewportCapture.GetStopToken();
		auto writeFile = [readback = std::move(readback), stop]() mutable
		{
			auto result = WriteViewportCaptureFile(std::move(readback), stop);
			return result;
		};

		std::future<ConsoleOutputRecord> result = std::async(std::launch::async, std::move(writeFile));
		m_viewportCapture.Track(std::move(result));
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		auto failure = ConsoleOutputRecord::Error(reason);
		m_ui.AppendConsoleOutput(std::move(failure), true);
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
		const char* reason = error.what();
		auto failure = ConsoleOutputRecord::Error(reason);
		m_ui.AppendConsoleOutput(std::move(failure), true);
		return false;
	}
}

void EditorApplication::Restart()
{
	const bool bRelaunchEditorProcess = RelaunchEditorProcess();
	if (bRelaunchEditorProcess)
	{
		m_engine.GetWindow().RequestClose();
	}
	else
	{
		auto restartError = ConsoleOutputRecord::Error("Editor restart could not launch a new process.");
		m_ui.AppendConsoleOutput(std::move(restartError), true);
	}
}

int RunEditorApplication(EditorShaderCompileAction compileShaders)
{
	const ApplicationRun runEditor = [&compileShaders](const RendererGraphicsLaunch& graphics)
	{
		EngineLoop engine("Sparkle Editor", graphics, true);
		const bool bIsRunning = engine.IsRunning();
		if (!bIsRunning)
		{
			return;
		}

		EditorApplication editor(engine, std::move(compileShaders));
		editor.Run();
	};

	const int runEditorApplication = LaunchApplication(L"Sparkle.EditorThread", "Sparkle Editor could not complete the operation", runEditor);
	return runEditorApplication;
}
