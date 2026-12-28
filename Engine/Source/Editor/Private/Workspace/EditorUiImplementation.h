// The editor workspace: owns every panel and decides what one frame of the editor shows.

#pragma once

#include "Editor/Public/EditorUi.h"
#include "Console/EditorConsolePanel.h"
#include "ImGui/EditorImGuiContext.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneOutlinerPanel.h"
#include "Settings/SettingsPanel.h"
#include "Viewport/ViewportPanel.h"

class EditorUiImplementation final
{
public:
	EditorUiImplementation(Window& window, InputSystem& input, GameWorld& world, LevelSession& levels, Renderer& renderer, EditorHostActions actions);

	EditorFrame BuildFrame(const ViewportPresentationSnapshot& presentation);

private:
	friend class EditorUi;

	void RefreshScene();
	void HandleShortcuts(bool bLevelChanging);
	void BeginInputRouting(bool bLevelChanging);

	float DrawMenuBar();
	void DrawShaderMenu();
	void DrawPanels(const ViewportPresentationSnapshot& presentation, float menuHeight);
	void DrawLevelStatus(bool bLoading) noexcept;

	EditorImGuiContext m_imguiContext;
	ConsoleVariableControlExecutor m_consoleVariables;
	EditorConsolePanel m_consolePanel;
	EditorSceneSession m_scene;
	SettingsPanel m_settingsPanel;
	SceneOutlinerPanel m_sceneOutlinerPanel;
	ViewportPanel m_viewportPanel;
	LevelSession& m_levelSession;
	Window& m_window;
	InputSystem& m_inputSystem;
	float m_outlinerWidth = 320.0f;
	float m_inspectorWidth = 560.0f;
	bool m_bShaderReloadRequested = false;
	bool m_bViewportCaptureRequested = false;
};
