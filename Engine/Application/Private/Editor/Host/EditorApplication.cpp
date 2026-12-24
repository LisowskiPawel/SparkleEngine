#include "EditorApplicationLaunch.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Editor/EditorOperations.h"
#include "Game/GameApplication.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "Host/Application.h"
#include "Renderer.h"
#include "Renderer/Public/RendererGraphicsLaunch.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "RenderingSettings/EngineRenderingSettingsPersistence.h"
#include "Editor/Public/UI.h"
#include "World/GameWorld.h"

#include <optional>
#include <string>
#include <utility>

#include <Windows.h>

class EditorApplication final
{
public:
	static void Run(EditorShaderCompileAction compileShaders, RendererGraphicsLaunch graphics);

private:
	static EditorHostServices BindUi(GameApplication& game, Renderer& renderer, EditorOperations& operations, std::optional<UI>& ui);
	static void RenderFrame(Renderer& renderer, UI& ui, EditorOperations& operations);
};

static bool RelaunchEditorProcess()
{
	const auto executable = Filesystem::GetExecutablePath();
	if (executable.empty())
	{
		return false;
	}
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

void EditorApplication::Run(EditorShaderCompileAction compileShaders, RendererGraphicsLaunch graphics)
{
	GameApplication game("Sparkle Editor");
	EditorOperations operations(std::move(compileShaders));
	std::optional<UI> ui;
	// Release presentation resources and settle capture promises before unwinding the Editor.
	auto renderer = game.CreateRenderer(graphics, true);
	if (!renderer || game.m_window.ShouldClose())
	{
		return;
	}

	game.m_inputSystem.BeginInputRoutingFrame(false, false);
	ui.emplace(BindUi(game, *renderer, operations, ui));
	while (game.BeginFrame())
	{
		operations.PublishCompletedWork(*renderer, *ui);
		const auto intent = game.m_cameraInput.Collect();
		const float deltaSeconds = static_cast<float>(game.m_frameDelta.count());
		const auto camera = ui->UpdateViewportCamera(intent, deltaSeconds);
		game.UpdateFrame(*renderer, {}, &camera);
		RenderFrame(*renderer, *ui, operations);
	}
	operations.Cancel();
}

EditorHostServices EditorApplication::BindUi(GameApplication& game, Renderer& renderer, EditorOperations& operations, std::optional<UI>& ui)
{
	GameWorld& world = *game.m_gameWorld;
	auto& window = game.m_window;

	EditorHostServices hostServices{
	    .Levels = *game.m_levelSession,
	    .AcquireWorldReadView = [&world] { return world.AcquireReadView(); },
	    .SubmitWorldEdit = [&world](WorldEditPayload payload, std::uint64_t generation) { return world.SubmitEdit(std::move(payload), generation); },
	    .SubmitRenderingSettings =
	        [&renderer](EngineRenderingSettingsState settings)
	    {
		    EngineRenderingSettingsPersistence::Write(settings);
		    renderer.SubmitRenderingSettings(std::move(settings));
	    },
	    .CaptureRenderingSettings = [&renderer] { return renderer.CaptureRenderingSettings(); },
	    .ConsoleVariables = [&renderer](CVarControlRequest request) { return renderer.ExecuteConsoleVariables(std::move(request)); },
	    .RequestRestart =
	        [&window, &ui]
	    {
		    if (RelaunchEditorProcess())
		    {
			    window.RequestClose();
		    }
		    else
		    {
			    ui->AppendConsoleOutput(ConsoleOutputRecord::Error("Editor restart could not launch a new process."), true);
		    }
	    },
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	    .ExternalCapture{.Observe = [&renderer] { return renderer.ObserveExternalCapture(); }, .Request = [&renderer](std::uint64_t generation) { renderer.RequestExternalCapture(generation); }},
#endif
	    .HostWindow = window,
	    .Input = game.m_inputSystem};

	if (operations.CanCompileShaders())
	{
		hostServices.CompileShaders = [&operations](bool bGenerateSymbols)
		{
			return operations.RecompileShaders(bGenerateSymbols);
		};
	}
	return hostServices;
}

void EditorApplication::RenderFrame(Renderer& renderer, UI& ui, EditorOperations& operations)
{
	const auto presentation = renderer.GetViewportPresentation();
	EditorFrame frame = ui.BuildFrame(presentation);
	renderer.SubmitUiRenderPacket(std::move(frame.Ui));
	renderer.OnRender();

	if (frame.bCaptureViewport)
	{
		operations.RequestCapture(renderer, ui);
	}
	renderer.SubmitViewportRenderRequest(frame.Viewport);
}

int RunEditorApplication(EditorShaderCompileAction compileShaders)
{
	return Application::Launch(
	    L"Sparkle.EditorThread",
	    "Sparkle Editor could not complete the operation",
	    [&](RendererGraphicsLaunch graphics) { EditorApplication::Run(std::move(compileShaders), graphics); });
}
