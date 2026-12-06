#include "PCH.h"

#include "UIImplementation.h"
#include "ImGui/EditorImGuiContext.h"
#include "Editor/Public/Icons/EditorIconService.h"

#include "EditorWorkspaceLayout.h"
#include "Workspace/MainMenuBarPanel.h"
#include "Scene/Inspection/SceneInspectorPanel.h"
#include "Scene/SceneOutlinerPanel.h"
#include "Settings/SettingsPanel.h"
#include "Viewport/ViewportPanel.h"
#include "Viewport/ViewportToolbar.h"
#include "Settings/EngineRenderingSettingsController.h"
#include "ImGui/ImGuiRenderPacketBuilder.h"
#include "Style/SparkleUiTheme.h"
#include "Viewport/EditorViewportSession.h"

#include <memory>
#include <utility>

void UI::Implementation::InitializeRenderingSettings(EditorHostServices& hostServices)
{
	EngineRenderingSettingsState state = hostServices.CaptureRenderingSettings ? hostServices.CaptureRenderingSettings() : EngineRenderingSettingsState{};
	m_renderingSettings = std::make_unique<EngineRenderingSettingsController>(std::move(state), std::move(hostServices.SubmitRenderingSettings), std::move(hostServices.CaptureRenderingSettings));
}

void UI::Implementation::InitializeWorkspace(std::function<void()> requestRestart)
{
	m_settingsPanel = std::make_unique<SettingsPanel>(*m_renderingSettings, std::move(requestRestart));
	InitializeViewport();
	InitializeScenePanels();
}

void UI::Implementation::InitializeViewport()
{
	m_viewportSession = std::make_unique<EditorViewportSession>();
	m_viewportToolbar = std::make_unique<ViewportToolbar>(*m_viewportSession, m_renderingSettings->GetState(), m_consoleVariables);
	m_viewportPanel = std::make_unique<ViewportPanel>();
	m_viewportPanel->SetExposureOverrides(m_viewportSession->GetSettings().Exposure);
}

void UI::Implementation::InitializeScenePanels()
{
	m_sceneOutlinerPanel = std::make_unique<SceneOutlinerPanel>(m_scene, EditorWorkspaceLayout::SceneOutlinerWidth);
	m_sceneInspectorPanel = std::make_unique<SceneInspectorPanel>(m_scene, EditorWorkspaceLayout::SceneInspectorWidth);
}

void UI::Implementation::InitializeImGuiContext()
{
	m_imguiContext = std::make_unique<EditorImGuiContext>(m_window, m_inputSystem);
	m_imguiContext->Initialize();
	ImGuiRenderPacketBuilder::ConfigureProducerContext();
	SparkleUiTheme::ConfigureTypography();
	m_icons = std::make_unique<EditorIconService>();
}

void UI::Implementation::SubscribeToWindowEvents()
{
	m_imguiContext->SubscribeToWindowEvents(
	    [this](Key key)
	    {
		    if (key != Key::Grave)
		    {
			    return false;
		    }
		    m_consolePanel.ToggleOpen();
		    return true;
	    });
}
