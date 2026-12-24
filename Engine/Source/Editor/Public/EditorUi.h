#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Editor/Public/Console/ConsoleOutput.h"

#include "Editor/Public/EditorAPI.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "Editor/Public/ExternalCapture/EditorExternalCaptureCommands.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldReadView.h"

#include <cstdint>
#include <functional>
#include <memory>

class InputSystem;
class LevelSession;
class Window;

struct EditorHostServices final
{
	LevelSession& Levels;
	std::function<WorldReadView()> AcquireWorldReadView;
	std::function<WorldEditResult(WorldEditPayload, std::uint64_t)> SubmitWorldEdit;
	std::function<void(EngineRenderingSettingsState)> SubmitRenderingSettings;
	std::function<EngineRenderingSettingsState()> CaptureRenderingSettings;
	CVarControlExecutor ConsoleVariables;
	std::function<ConsoleOutputRecord(bool)> CompileShaders;
	std::function<void()> RequestRestart;
	EditorExternalCaptureCommands ExternalCapture;
	Window& HostWindow;
	InputSystem& Input;
};

struct EditorFrame final
{
	UiRenderPacket Ui;
	ViewportRenderRequest Viewport;
	bool bCaptureViewport = false;
};

class SPARKLE_EDITOR_API EditorUi final
{
public:
	explicit EditorUi(EditorHostServices hostServices);

	~EditorUi() noexcept;

	EditorUi(const EditorUi&) = delete;
	EditorUi& operator=(const EditorUi&) = delete;
	EditorUi(EditorUi&&) = delete;
	EditorUi& operator=(EditorUi&&) = delete;

	RenderViewCameraData UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds);
	void AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole = false);
	bool ConsumeShaderReloadRequest() noexcept;
	EditorFrame BuildFrame(const ViewportPresentationSnapshot& presentation);

private:
	class Implementation;
	std::unique_ptr<Implementation> m_implementation;
};
