#include "UIImplementation.h"
#include "ImGui/ImGuiRenderPacketBuilder.h"
#include "Editor/Public/Icons/EditorIconService.h"
#include "Style/SparkleUiTheme.h"
#include "Timer.h"
#include "Window/Window.h"
#include "Workspace/EditorWorkspaceLayout.h"

#include <imgui.h>

#include <memory>
#include <stdexcept>
#include <utility>

void UI::Implementation::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_console.Append(std::move(record));
	if (bShowConsole)
	{
		m_consolePanel.RequestFocus();
	}
}

RenderViewCameraData UI::Implementation::UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds)
{
	m_scene.Refresh();
	m_viewportPanel.SetExposureOverrides(m_viewportSession.GetSettings().GetState().Exposure);
	const EditorSceneModel& model = m_scene.GetModel();
	if (!model.GetWorld().IsValid())
	{
		return {};
	}

	const RenderViewportExtent extent = m_viewportPanel.GetRenderRequest().Extent;
	m_viewportSession.SynchronizeWorld(model.GetWorld().GetCameras(), model.GetWorld().GetGeneration());
	return m_viewportSession.UpdateCamera(intent, deltaSeconds, extent);
}

static EngineRenderingSettingsController MakeRenderingSettings(EditorHostServices& host)
{
	auto initial = host.CaptureRenderingSettings ? host.CaptureRenderingSettings() : EngineRenderingSettingsState{};
	return EngineRenderingSettingsController(std::move(initial), std::move(host.SubmitRenderingSettings), std::move(host.CaptureRenderingSettings));
}

UI::Implementation::Implementation(EditorHostServices hostServices) :
    m_imguiContext(hostServices.HostWindow, hostServices.Input),
    m_consoleVariables(std::move(hostServices.ConsoleVariables)),
    m_console(
        ConsoleCommandActions{
            .Variables = m_consoleVariables,
            .ReloadShaders =
                [this]()
            {
	            m_bShaderReloadRequested = true;
	            return ConsoleCommandResult::Success();
            }}),
    m_consolePanel(m_console),
    m_scene(EditorSceneSource{.AcquireReadView = std::move(hostServices.AcquireWorldReadView), .MaterialVariants = std::move(hostServices.MaterialVariants)}, std::move(hostServices.SubmitWorldEdit)),
    m_renderingSettings(MakeRenderingSettings(hostServices)),
    m_sceneOutlinerPanel(m_scene, EditorWorkspaceLayout::SceneOutlinerWidth),
    m_sceneInspectorPanel(m_scene, EditorWorkspaceLayout::SceneInspectorWidth),
    m_viewportToolbar(m_viewportSession.GetSettings(), m_renderingSettings.GetState(), m_consoleVariables),
    m_settingsPanel(m_renderingSettings, std::move(hostServices.RequestRestart)),
    m_timer(hostServices.GameTimer),
    m_levelSession(hostServices.Levels),
    m_window(hostServices.HostWindow),
    m_inputSystem(hostServices.Input)
{
	m_imguiContext.Initialize();
	ImGuiRenderPacketBuilder::ConfigureProducerContext();
	SparkleUiTheme::ConfigureTypography();
	m_icons = std::make_unique<EditorIconService>();
	m_imguiContext.ApplyDpiScale(m_window.GetDpiScale());
	if (!m_imguiContext.InitializePlatformBackend())
	{
		throw std::runtime_error("Editor platform backend initialization failed.");
	}

	m_imguiContext.SubscribeToWindowEvents([this] { m_consolePanel.ToggleOpen(); });
}

UI::Implementation::~Implementation() noexcept
{
	m_imguiContext.UnsubscribeFromWindowEvents();
}

void UI::Implementation::Update()
{
	const float deltaSeconds = m_timer.GetFrameCount() == 0 ? 1.0f / 60.0f : static_cast<float>(m_timer.GetDelta().count());
	m_imguiContext.BeginFrame(deltaSeconds);
	Build();
	m_renderPacket = ImGuiRenderPacketBuilder{}.Build(*ImGui::GetDrawData(), UiPresentationMode::Viewport, m_viewportPanel.GetDisplayedGeneration());
}
