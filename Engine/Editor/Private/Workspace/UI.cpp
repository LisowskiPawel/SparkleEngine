#include "UI.h"
#include "UIImplementation.h"

#include <utility>

UI::UI(EditorHostServices hostServices) :
    m_implementation(std::make_unique<Implementation>(std::move(hostServices)))
{
}

UI::~UI() noexcept = default;

const ViewportRenderRequest& UI::GetViewportRenderRequest() const noexcept
{
	return m_implementation->m_viewportPanel.GetRenderRequest();
}

RenderViewCameraData UI::UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds)
{
	return m_implementation->UpdateViewportCamera(intent, deltaSeconds);
}

void UI::SetViewportOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept
{
	m_implementation->m_viewportPanel.SetOverlay(std::move(overlay));
}

void UI::SetViewportPresentation(const ViewportPresentationSnapshot& presentation) noexcept
{
	m_implementation->m_viewportPanel.SetPresentation(presentation);
}

void UI::SetShaderCompileHandler(std::function<ConsoleCommandResult(bool)> handler)
{
	m_implementation->m_console.SetShaderCompileHandler(std::move(handler));
}

void UI::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_implementation->AppendConsoleOutput(std::move(record), bShowConsole);
}

bool UI::ConsumeShaderReloadRequest() noexcept
{
	return std::exchange(m_implementation->m_bShaderReloadRequested, false);
}

bool UI::ConsumeViewportCaptureRequest() noexcept
{
	return std::exchange(m_implementation->m_bViewportCaptureRequested, false);
}

UiRenderPacket UI::ConsumeRenderPacket()
{
	return std::move(m_implementation->m_renderPacket);
}

void UI::Update()
{
	m_implementation->Update();
}
