// The editor workspace: owns every panel and decides what one frame of the editor shows.

#pragma once

#include "Editor/Public/EditorUi.h"
#include "Console/EditorConsolePanel.h"
#include "ImGui/EditorImGuiContext.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneOutlinerPanel.h"
#include "Settings/SettingsPanel.h"
#include "Viewport/ViewportPanel.h"
#include "EditorWorkspaceLayout.h"

class EditorUiImplementation final
{
public:
	explicit EditorUiImplementation(EditorHostServices hostServices);

	EditorFrame BuildFrame(const ViewportPresentationSnapshot& presentation);

private:
	friend class EditorUi;

	void BeginInputRouting(bool bDisableInteraction);
	float DrawMenuBar();
	void DrawShaderMenu();
	void DrawWorkspace(const ViewportPresentationSnapshot& presentation, bool bDisableInteraction);
	void BuildCenterWorkspace(const ViewportPresentationSnapshot& presentation, float mainMenuBarHeight, bool bDisableInteraction);
	void DrawLevelStatus(bool bLoading) noexcept;

	void HandleShortcuts(bool bDisableInteraction);

	EditorImGuiContext m_imguiContext;
	CVarControlExecutor m_consoleVariables;
	EditorConsolePanel m_consolePanel;
	EditorSceneSession m_scene;
	SettingsPanel m_settingsPanel;
	SceneOutlinerPanel m_sceneOutlinerPanel;
	ViewportPanel m_viewportPanel;
	LevelSession& m_levelSession;
	Window& m_window;
	InputSystem& m_inputSystem;
	EditorWorkspaceLayout m_layout;
	bool m_bShaderReloadRequested = false;
	bool m_bViewportCaptureRequested = false;
};
