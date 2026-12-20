#include "UIImplementation.h"
#include "ImGui/ImGuiRenderPacketBuilder.h"
#include "Timer.h"
#include "Workspace/EditorWorkspaceLayout.h"

#include <imgui.h>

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
	const WorldReadView& world = m_scene.GetWorld();
	if (!world.IsValid())
	{
		return {};
	}

	m_viewportSession.SynchronizeWorld(world);
	return m_viewportSession.UpdateCamera(intent, deltaSeconds);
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
			}
		}),
	m_consolePanel(m_console),
	m_scene(EditorSceneSource{.AcquireReadView = std::move(hostServices.AcquireWorldReadView), .MaterialVariants = std::move(hostServices.MaterialVariants)}, std::move(hostServices.SubmitWorldEdit)),
	m_renderingSettings(std::move(hostServices.SubmitRenderingSettings), std::move(hostServices.CaptureRenderingSettings)),
	m_sceneOutlinerPanel(m_scene, EditorWorkspaceLayout::SceneOutlinerWidth),
	m_sceneInspectorPanel(m_scene, EditorWorkspaceLayout::SceneInspectorWidth),
	m_viewportPanel(m_viewportSession.GetSettings(), m_renderingSettings.GetState(), m_consoleVariables, std::move(hostServices.ExternalCapture)),
	m_settingsPanel(m_renderingSettings, std::move(hostServices.RequestRestart)),
	m_timer(hostServices.GameTimer),
	m_levelSession(hostServices.Levels),
	m_window(hostServices.HostWindow),
	m_inputSystem(hostServices.Input)
{
	m_imguiContext.Initialize([this] { m_consolePanel.ToggleOpen(); });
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
	m_renderPacket = BuildViewportUiPacket(*ImGui::GetDrawData(), m_viewportPanel.GetDisplayedGeneration());
}
