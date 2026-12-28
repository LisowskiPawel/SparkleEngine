// The editor's user interface as its host application sees it: what the host must provide and what each frame hands back.

#pragma once

#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Editor/Public/Console/ConsoleOutputRecord.h"
#include "Editor/Public/EditorAPI.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"

#include <functional>
#include <memory>

class EditorUiImplementation;
class GameWorld;
class InputSystem;
class LevelSession;
class Renderer;
class Window;

// Commands handled by the host. Compilation is optional for hosts without the shader tool.
struct EditorHostActions final
{
	ConsoleVariableControlExecutor ConsoleVariables;
	std::function<ConsoleOutputRecord(bool)> CompileShaders;
	std::function<void()> RequestRestart;
};

struct EditorFrame final
{
	UiRenderPacket Ui;
	ViewportRenderRequest Viewport;
	bool bCaptureViewport = false;
	bool bReloadShaders = false;
};

class SPARKLE_EDITOR_API EditorUi final
{
public:
	// The window, input, world, level session and renderer outlive the UI.
	EditorUi(Window& window, InputSystem& input, GameWorld& world, LevelSession& levels, Renderer& renderer, EditorHostActions actions);

	~EditorUi() noexcept;

	EditorUi(const EditorUi&) = delete;
	EditorUi& operator=(const EditorUi&) = delete;

	RenderViewCameraData UpdateViewportCamera(float deltaSeconds);
	void AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole = false);
	EditorFrame BuildFrame(const ViewportPresentationSnapshot& presentation);

private:
	std::unique_ptr<EditorUiImplementation> m_implementation;
};
