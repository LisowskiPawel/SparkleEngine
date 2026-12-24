#include "UIImplementation.h"

#include <utility>

UI::UI(EditorHostServices hostServices) :
	m_implementation(std::make_unique<Implementation>(std::move(hostServices)))
{
}

UI::~UI() noexcept = default;

RenderViewCameraData UI::UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds)
{
	m_implementation->m_scene.Refresh();
	return m_implementation->m_viewportPanel.UpdateCamera(m_implementation->m_scene.GetWorld(), intent, deltaSeconds);
}

void UI::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_implementation->m_consolePanel.Append(std::move(record));
	if (bShowConsole)
	{
		m_implementation->m_consolePanel.RequestFocus();
	}
}

bool UI::ConsumeShaderReloadRequest() noexcept
{
	return std::exchange(m_implementation->m_bShaderReloadRequested, false);
}

EditorFrame UI::BuildFrame(const ViewportPresentationSnapshot& presentation)
{
	return m_implementation->BuildFrame(presentation);
}

UI::Implementation::Implementation(EditorHostServices hostServices) :
	m_imguiContext(hostServices.HostWindow),
	m_consoleVariables(std::move(hostServices.ConsoleVariables)),
	m_consolePanel(
		ConsoleCommandActions{
			.Variables = m_consoleVariables,
			.CompileShaders = std::move(hostServices.CompileShaders),
			.ReloadShaders =
			[this]
			{
				m_bShaderReloadRequested = true;
				return ConsoleOutputRecord::Success();
			}
		}),
	m_scene(std::move(hostServices.AcquireWorldReadView), std::move(hostServices.SubmitWorldEdit)),
	m_settingsPanel(std::move(hostServices.SubmitRenderingSettings), std::move(hostServices.CaptureRenderingSettings), std::move(hostServices.RequestRestart)),
	m_sceneOutlinerPanel(m_scene),
	m_viewportPanel(m_settingsPanel.GetState(), m_consoleVariables, std::move(hostServices.ExternalCapture)),
	m_levelSession(hostServices.Levels),
	m_window(hostServices.HostWindow),
	m_inputSystem(hostServices.Input)
{
}
