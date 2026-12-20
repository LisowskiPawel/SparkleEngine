#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Editor/Public/Console/ConsoleOutput.h"

#include "EditorAPI.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"
#include "ExternalCapture/EditorExternalCaptureCommands.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "GameFramework/Public/World/WorldEditCommand.h"
#include "GameFramework/Public/World/WorldMaterialVariantView.h"
#include "GameFramework/Public/World/WorldReadView.h"

#include <cstdint>
#include <functional>
#include <memory>

class Timer;
class InputSystem;
class LevelSession;
class Window;

struct EditorHostServices final
{
	Timer& GameTimer;
	LevelSession* Levels = nullptr;
	std::function<WorldReadView()> AcquireWorldReadView;
	std::function<WorldMaterialVariantView()> MaterialVariants;
	std::function<WorldEditResult(WorldEditPayload, std::uint64_t)> SubmitWorldEdit;
	std::function<void(EngineRenderingSettingsState)> SubmitRenderingSettings;
	std::function<EngineRenderingSettingsState()> CaptureRenderingSettings;
	CVarControlExecutor ConsoleVariables;
	std::function<void()> RequestRestart;
	EditorExternalCaptureCommands ExternalCapture;
	Window& HostWindow;
	InputSystem& Input;
};

class SPARKLE_EDITOR_API UI final
{
public:
	explicit UI(EditorHostServices hostServices);

	~UI() noexcept;

	UI(const UI&) = delete;
	UI& operator=(const UI&) = delete;
	UI(UI&&) = delete;
	UI& operator=(UI&&) = delete;

	const ViewportRenderRequest& GetViewportRenderRequest() const noexcept;
	RenderViewCameraData UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds);
	void SetViewportPresentation(const ViewportPresentationSnapshot& presentation) noexcept;
	void SetShaderCompileHandler(std::function<ConsoleCommandResult(bool)> handler);
	void AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole = false);
	bool ConsumeShaderReloadRequest() noexcept;
	bool ConsumeViewportCaptureRequest() noexcept;
	UiRenderPacket ConsumeRenderPacket();

	void Update();

private:
	class Implementation;
	std::unique_ptr<Implementation> m_implementation;
};
