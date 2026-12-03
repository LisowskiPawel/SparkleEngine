#include "PCH.h"

#include "UIImplementation.h"
#include "ImGui/EditorImGuiContext.h"

#include "EditorWorkspaceLayout.h"
#include "Input/InputSystem.h"
#include "Level/LevelSession.h"
#include "Workspace/MainMenuBarPanel.h"
#include "Scene/Inspection/SceneInspectorPanel.h"
#include "Scene/SceneOutlinerPanel.h"
#include "Settings/SettingsPanel.h"
#include "Viewport/ViewportPanel.h"
#include "Viewport/ViewportToolbar.h"
#include "Timer.h"

#include <imgui.h>

#include <algorithm>
#include <string_view>

void UI::Implementation::NewFrame()
{
	const float deltaSeconds = static_cast<float>(m_timer.GetDelta(TimeDomain::Unscaled, TimeUnit::Seconds));
	m_imguiContext->BeginFrame(deltaSeconds);
}

void UI::Implementation::Build()
{
	EditorTransactionHistory& history = m_scene.GetHistory();
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		history.FinishInteraction();
	}
	m_scene.Refresh();
	const bool bDisableInteraction = m_levelSession != nullptr && m_levelSession->IsLevelChangeInProgress();
	HandleTransactionShortcuts(bDisableInteraction);
	BeginInputRouting(bDisableInteraction);
	const MainMenuFrame menu = m_mainMenuBar.Draw(m_levelSession, m_window, m_console.CanCompileShaders());
	ExecuteMenuAction(menu.Action);
	m_sceneOutlinerPanel->BuildUI(menu.Height, bDisableInteraction);
	BuildCenterWorkspace(bDisableInteraction, menu.Height);
	m_sceneInspectorPanel->BuildUI(menu.Height, bDisableInteraction);
	m_settingsPanel->BuildUI(bDisableInteraction);

	m_mainMenuBar.DrawHelpWindow();
	DrawLevelStatus(bDisableInteraction);

	if (!ImGui::IsAnyItemActive())
	{
		history.FinishInteraction();
	}
	ImGui::Render();
}

void UI::Implementation::HandleTransactionShortcuts(bool bDisableInteraction)
{
	const EditorSceneModel& model = m_scene.GetModel();
	if (bDisableInteraction || ImGui::GetIO().WantTextInput)
	{
		return;
	}

	if (!model.HasWorld())
	{
		return;
	}

	EditorTransactionHistory& history = m_scene.GetHistory();
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
	{
		(void) history.Undo(model.GetWorldGeneration());
	}
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal))
	{
		(void) history.Redo(model.GetWorldGeneration());
	}
}

void UI::Implementation::BeginInputRouting(bool bDisableInteraction)
{
	const ImGuiIO& io = ImGui::GetIO();
	const bool bPopupOpen = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
	const bool bInteractionBlocked = bDisableInteraction || bPopupOpen;
	// Keyboard navigation can claim a focused viewport even while camera look owns the pointer.
	const bool bUiKeyboardCapture = io.WantCaptureKeyboard && !m_inputSystem.IsMouseCaptured();
	const bool bTextInputActive = io.WantTextInput || bUiKeyboardCapture;
	m_inputSystem.BeginInputRoutingFrame(bInteractionBlocked, bTextInputActive);
}

void UI::Implementation::ExecuteMenuAction(MainMenuAction action)
{
	switch (action)
	{
		case MainMenuAction::None:
			return;
		case MainMenuAction::CaptureViewport:
			m_viewportPanel->RequestOutputAction(ViewportOutputAction::CapturePresentation);
			return;
		case MainMenuAction::CompileShaders:
		case MainMenuAction::CompileShaderSymbols:
			m_console.CompileShaders(action == MainMenuAction::CompileShaderSymbols);
			m_consolePanel.RequestFocus();
			return;
		case MainMenuAction::ReloadShaders:
			m_bShaderReloadRequested = true;
			return;
		case MainMenuAction::OpenConsole:
			m_consolePanel.RequestFocus();
			return;
		case MainMenuAction::OpenSettings:
			m_settingsPanel->Open();
			return;
	}
}

void UI::Implementation::BuildCenterWorkspace(bool bDisableInteraction, float mainMenuBarHeight)
{
	const ImGuiIO& io = ImGui::GetIO();
	const float outlinerWidth = m_sceneOutlinerPanel->GetWidth();
	const float inspectorWidth = m_sceneInspectorPanel->GetWidth();
	const float availableCenterHeight = (std::max) (0.0f, io.DisplaySize.y - mainMenuBarHeight);
	const float viewportWidth = (std::max) (EditorWorkspaceLayout::MinimumViewportExtent, io.DisplaySize.x - outlinerWidth - inspectorWidth);

	const std::string_view activeLevelName = m_levelSession != nullptr ? m_levelSession->GetActiveLevelName() : std::string_view{};
	const RenderViewMode viewMode = m_viewportPanel->GetRenderRequest().ViewMode;
	const ViewportToolbarFrame toolbar = m_viewportToolbar->Draw(outlinerWidth, mainMenuBarHeight, viewportWidth, activeLevelName, viewMode, bDisableInteraction);
	if (toolbar.SelectedViewMode)
	{
		m_viewportPanel->SetViewMode(*toolbar.SelectedViewMode);
	}
	const float availableViewportHeight = (std::max) (0.0f, availableCenterHeight - toolbar.Height);
	const float consoleDockHeight = m_consolePanel.GetDockHeight(availableViewportHeight);
	const ImVec2 position(outlinerWidth, mainMenuBarHeight + toolbar.Height);
	const ImVec2 size(viewportWidth, (std::max) (EditorWorkspaceLayout::MinimumViewportExtent, availableViewportHeight - consoleDockHeight));
	const auto input = m_viewportPanel->Draw(position, size, *m_icons, bDisableInteraction);
	if (input)
	{
		m_inputSystem.RegisterInputTargetRegion(input->Left, input->Top, input->Right, input->Bottom, InputLayer::Gameplay);
	}

	m_consolePanel.BuildDockedUI(outlinerWidth, mainMenuBarHeight + availableCenterHeight, viewportWidth, consoleDockHeight, availableViewportHeight, bDisableInteraction);
}
