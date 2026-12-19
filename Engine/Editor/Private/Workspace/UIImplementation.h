#pragma once

#include "UI.h"
#include "Console/ConsoleSession.h"
#include "Console/EditorConsolePanel.h"
#include "ImGui/EditorImGuiContext.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/Inspection/SceneInspectorPanel.h"
#include "Scene/SceneOutlinerPanel.h"
#include "Settings/EngineRenderingSettingsController.h"
#include "Settings/SettingsPanel.h"
#include "Viewport/EditorViewportSession.h"
#include "Viewport/ViewportPanel.h"
#include "Viewport/ViewportToolbar.h"

class EditorIconService;

class UI::Implementation final
{
public:
	explicit Implementation(EditorHostServices hostServices);
	~Implementation() noexcept;

	RenderViewCameraData UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds);

	void AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole);

	void Update();

private:
	friend class UI;

	void Build();
	void BeginInputRouting(bool bDisableInteraction);
	float DrawMenuBar();
	void DrawShaderMenu();
	void DrawHelpWindow() noexcept;
	void BuildCenterWorkspace(bool bDisableInteraction, float mainMenuBarHeight);
	void DrawLevelStatus(bool bLoading) noexcept;

	void HandleTransactionShortcuts(bool bDisableInteraction);

	EditorImGuiContext m_imguiContext;
	CVarControlExecutor m_consoleVariables;
	ConsoleSession m_console;
	EditorConsolePanel m_consolePanel;
	std::unique_ptr<EditorIconService> m_icons;
	EditorSceneSession m_scene;
	EngineRenderingSettingsController m_renderingSettings;
	EditorViewportSession m_viewportSession;
	SceneOutlinerPanel m_sceneOutlinerPanel;
	SceneInspectorPanel m_sceneInspectorPanel;
	ViewportToolbar m_viewportToolbar;
	ViewportPanel m_viewportPanel;
	SettingsPanel m_settingsPanel;
	Timer& m_timer;
	LevelSession* m_levelSession = nullptr;
	Window& m_window;
	InputSystem& m_inputSystem;
	UiRenderPacket m_renderPacket;
	bool m_bHelpOpen = false;
	bool m_bShaderReloadRequested = false;
	bool m_bViewportCaptureRequested = false;
};
