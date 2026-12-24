#include "UIImplementation.h"
#include "Workspace/EditorWorkspaceLayout.h"

#include <utility>

void UI::Implementation::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_consolePanel.Append(std::move(record));
	if (bShowConsole)
	{
		m_consolePanel.RequestFocus();
	}
}

RenderViewCameraData UI::Implementation::UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds)
{
	m_scene.Refresh();
	return m_viewportPanel.UpdateCamera(m_scene.GetWorld(), intent, deltaSeconds);
}

UI::Implementation::Implementation(EditorHostServices hostServices) :
    m_imguiContext(hostServices.HostWindow),
    m_consoleVariables(std::move(hostServices.ConsoleVariables)),
    m_consolePanel(
        ConsoleCommandActions{
            .Variables = m_consoleVariables,
            .CompileShaders = std::move(hostServices.CompileShaders),
            .ReloadShaders =
                [this]()
            {
	            m_bShaderReloadRequested = true;
	            return ConsoleOutputRecord::Success();
            }}),
    m_scene(std::move(hostServices.AcquireWorldReadView), std::move(hostServices.SubmitWorldEdit)),
    m_settingsPanel(std::move(hostServices.SubmitRenderingSettings), std::move(hostServices.CaptureRenderingSettings), std::move(hostServices.RequestRestart)),
    m_sceneOutlinerPanel(m_scene),
    m_viewportPanel(m_settingsPanel.GetState(), m_consoleVariables, std::move(hostServices.ExternalCapture)),
    m_levelSession(hostServices.Levels),
    m_window(hostServices.HostWindow),
    m_inputSystem(hostServices.Input)
{
	m_imguiContext.Initialize(m_consolePanel);
}

UI::Implementation::~Implementation() noexcept
{
	m_imguiContext.UnsubscribeFromWindowEvents();
}
