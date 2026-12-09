#include "PCH.h"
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
	return m_implementation->GetViewportRenderRequest();
}

RenderViewCameraData UI::UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds)
{
	return m_implementation->UpdateViewportCamera(intent, deltaSeconds);
}

void UI::SetViewportOverlay(std::unique_ptr<ViewportOverlay> overlay) noexcept
{
	m_implementation->SetViewportOverlay(std::move(overlay));
}

void UI::SetViewportPresentation(const ViewportPresentationSnapshot& presentation) noexcept
{
	m_implementation->SetViewportPresentation(presentation);
}

void UI::SetShaderCompileHandler(std::function<ConsoleCommandResult(bool)> handler)
{
	m_implementation->SetShaderCompileHandler(std::move(handler));
}

void UI::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_implementation->AppendConsoleOutput(std::move(record), bShowConsole);
}

bool UI::ConsumeShaderReloadRequest() noexcept
{
	return m_implementation->ConsumeShaderReloadRequest();
}

bool UI::ConsumeViewportCaptureRequest() noexcept
{
	return m_implementation->ConsumeViewportCaptureRequest();
}

UiRenderPacket UI::ConsumeRenderPacket()
{
	return m_implementation->ConsumeRenderPacket();
}

void UI::Update()
{
	m_implementation->Update();
}
