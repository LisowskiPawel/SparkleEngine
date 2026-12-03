#pragma once

#include "UI.h"
#include "Console/ConsoleSession.h"
#include "Console/EditorConsolePanel.h"
#include "Scene/EditorSceneSession.h"
#include "Workspace/MainMenuBarPanel.h"

class EditorIconService;
class EditorImGuiContext;
class Timer;
class SceneOutlinerPanel;
class SceneInspectorPanel;
class ViewportPanel;
class ViewportToolbar;
class EditorViewportSession;
class SettingsPanel;
class EngineRenderingSettingsController;
class InputSystem;
class LevelSession;
class Window;
class ImGuiRenderPacketBuilder;

class UI::Implementation final
{
public:
	explicit Implementation(EditorHostServices hostServices);
	~Implementation() noexcept;

	const ViewportRenderRequest& GetViewportRenderRequest() const noexcept;
	RenderViewCameraData UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds);
	void SetViewportOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept;
	void SetViewportRenderProducts(const ViewportRenderProducts& products) noexcept;
	void SetViewportFinalColorTexture(UiTextureHandle texture) noexcept;
	void SetShaderCompileHandler(std::function<ConsoleCommandResult(bool)> handler);

	void AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole);

	bool ConsumeShaderReloadRequest() noexcept;
	ViewportOutputAction ConsumeViewportOutputAction() noexcept;
	UiRenderPacket ConsumeRenderPacket();

	void Update();

private:
	void NewFrame();

	void Build();
	void BeginInputRouting(bool bDisableInteraction);
	void ExecuteMenuAction(MainMenuAction action);
	void BuildCenterWorkspace(bool bDisableInteraction, float mainMenuBarHeight);
	void DrawLevelStatus(bool bLoading) noexcept;

	void InitializeImGuiContext();
	void InitializeRenderingSettings(EditorHostServices& hostServices);

	void InitializeWorkspace(std::function<void()> requestRestart);
	void InitializeViewport();
	void InitializeScenePanels();
	void HandleTransactionShortcuts(bool bDisableInteraction);

	void SubscribeToWindowEvents();

	std::unique_ptr<EditorImGuiContext> m_imguiContext;
	CVarControlExecutor m_consoleVariables;
	ConsoleSession m_console;
	EditorConsolePanel m_consolePanel;
	std::unique_ptr<EditorIconService> m_icons;
	EditorSceneSession m_scene;
	std::unique_ptr<EngineRenderingSettingsController> m_renderingSettings;
	std::unique_ptr<EditorViewportSession> m_viewportSession;
	MainMenuBarPanel m_mainMenuBar;
	std::unique_ptr<SceneOutlinerPanel> m_sceneOutlinerPanel;
	std::unique_ptr<SceneInspectorPanel> m_sceneInspectorPanel;
	std::unique_ptr<ViewportToolbar> m_viewportToolbar;
	std::unique_ptr<ViewportPanel> m_viewportPanel;
	std::unique_ptr<SettingsPanel> m_settingsPanel;
	Timer& m_timer;
	LevelSession* m_levelSession = nullptr;
	Window& m_window;
	InputSystem& m_inputSystem;
	std::unique_ptr<ImGuiRenderPacketBuilder> m_renderPacketBuilder;
	UiRenderPacket m_renderPacket;
	bool m_bShaderReloadRequested = false;
};
