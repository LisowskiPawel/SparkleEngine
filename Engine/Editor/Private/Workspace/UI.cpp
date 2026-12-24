#include "UI.h"
#include "UIImplementation.h"

#include <utility>

UI::UI(EditorHostServices hostServices) :
    m_implementation(std::make_unique<Implementation>(std::move(hostServices)))
{
}

UI::~UI() noexcept = default;

RenderViewCameraData UI::UpdateViewportCamera(const CameraInputIntent& intent, float deltaSeconds)
{
	return m_implementation->UpdateViewportCamera(intent, deltaSeconds);
}

void UI::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_implementation->AppendConsoleOutput(std::move(record), bShowConsole);
}

bool UI::ConsumeShaderReloadRequest() noexcept
{
	return std::exchange(m_implementation->m_bShaderReloadRequested, false);
}

EditorFrame UI::BuildFrame(const ViewportPresentationSnapshot& presentation)
{
	return m_implementation->BuildFrame(presentation);
}
