#include "Workspace/EditorUiImplementation.h"

#include "Workspace/EditorWorkspaceLayout.h"
#include "ImGui/ImGuiRenderPacketBuilder.h"
#include "Platform/Public/Input/InputSystem.h"
#include "GameFramework/Public/Level/LevelSession.h"
#include "Scene/Inspection/SceneInspectorPanel.h"

#include <imgui.h>

#include <algorithm>
#include <utility>

EditorFrame EditorUi::Implementation::BuildFrame(const ViewportPresentationSnapshot& presentation)
{
	m_imguiContext.BeginFrame(m_inputSystem.IsMouseCaptured());
	EditorTransactionHistory& history = m_scene.GetHistory();
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		history.FinishInteraction();
	}
	m_scene.Refresh();
	const bool bDisableInteraction = m_levelSession.IsLevelChangeInProgress();
	HandleShortcuts(bDisableInteraction);
	BeginInputRouting(bDisableInteraction);
	DrawWorkspace(presentation, bDisableInteraction);

	if (!ImGui::IsAnyItemActive())
	{
		history.FinishInteraction();
	}
	ImGui::Render();
	return {
		.Ui = BuildViewportUiPacket(*ImGui::GetDrawData(), presentation.Generation),
		.Viewport = m_viewportPanel.GetRenderRequest(),
		.bCaptureViewport = std::exchange(m_bViewportCaptureRequested, false)
	};
}

void EditorUi::Implementation::DrawWorkspace(const ViewportPresentationSnapshot& presentation, bool bDisableInteraction)
{
	const float menuHeight = DrawMenuBar();
	m_sceneOutlinerPanel.BuildUI(menuHeight, m_layout.OutlinerWidth, bDisableInteraction);
	BuildCenterWorkspace(presentation, menuHeight, bDisableInteraction);
	DrawSceneInspector(m_scene, menuHeight, m_layout.InspectorWidth, bDisableInteraction);
	m_settingsPanel.BuildUI(bDisableInteraction);
	DrawLevelStatus(bDisableInteraction);
}

void EditorUi::Implementation::HandleShortcuts(bool bDisableInteraction)
{
	if (ImGui::GetIO().WantTextInput)
	{
		return;
	}
	if (ImGui::IsKeyPressed(ImGuiKey_GraveAccent, false))
	{
		m_consolePanel.ToggleOpen();
	}
	if (bDisableInteraction || !m_scene.GetWorld().IsValid())
	{
		return;
	}

	EditorTransactionHistory& history = m_scene.GetHistory();
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
	{
		history.Undo();
	}
	else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal))
	{
		history.Redo();
	}
}

void EditorUi::Implementation::BeginInputRouting(bool bDisableInteraction)
{
	const ImGuiIO& io = ImGui::GetIO();
	const bool bPopupOpen = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
	const bool bInteractionBlocked = bDisableInteraction || bPopupOpen;
	// Keyboard navigation can claim a focused viewport even while camera look owns the pointer.
	const bool bUiKeyboardCapture = io.WantCaptureKeyboard && !m_inputSystem.IsMouseCaptured();
	const bool bTextInputActive = io.WantTextInput || bUiKeyboardCapture;
	m_inputSystem.BeginInputRoutingFrame(bInteractionBlocked, bTextInputActive);
}

void EditorUi::Implementation::BuildCenterWorkspace(const ViewportPresentationSnapshot& presentation, float mainMenuBarHeight, bool bDisableInteraction)
{
	const ImGuiIO& io = ImGui::GetIO();
	const float availableCenterHeight = (std::max)(0.0f, io.DisplaySize.y - mainMenuBarHeight);
	const float viewportWidth = (std::max)(EditorWorkspaceLayout::MinimumViewportExtent, io.DisplaySize.x - m_layout.OutlinerWidth - m_layout.InspectorWidth);

	const auto activeLevelName = m_levelSession.GetActiveLevelName();
	const ImVec2 position(m_layout.OutlinerWidth, mainMenuBarHeight);
	const float consoleHeight = m_consolePanel.GetDockHeight(availableCenterHeight);
	const ImVec2 size(viewportWidth, availableCenterHeight - consoleHeight);
	const auto input = m_viewportPanel.Draw(position, size, activeLevelName, presentation, bDisableInteraction);
	if (input)
	{
		m_inputSystem.SetViewportInputRegion(input->Left, input->Top, input->Right, input->Bottom);
	}
	const ImVec2 consolePosition(position.x, position.y + size.y);
	m_consolePanel.BuildUI(consolePosition, ImVec2(size.x, consoleHeight), bDisableInteraction);
}
