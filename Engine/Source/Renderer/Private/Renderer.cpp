// The renderer as the rest of the engine sees it: the single entry point for submitting frames and making requests of it.

#include "Renderer/Public/Renderer.h"

#include "Concurrency/RenderThread.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "RendererExternalRuntime.h"
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#include "Platform/Public/Window/Window.h"

#include <optional>

class RendererFacadeState final
{
public:
	explicit RendererFacadeState(const RendererGraphicsLaunch& graphicsLaunch) :
		ExternalRuntime(graphicsLaunch)
	{
	}

	RendererExternalRuntime ExternalRuntime;
	std::optional<RenderThread> Thread;
};

std::unique_ptr<Renderer> Renderer::Create(Window& window, const RendererGraphicsLaunch& graphicsLaunch, const TaskLanes& tasks, bool bUiRenderPackets)
{
	auto state = std::make_unique<RendererFacadeState>(graphicsLaunch);
	window.PollEvents();
	const bool bShouldClose = window.ShouldClose();
	if (bShouldClose)
	{
		return {};
	}

	const auto& deviceDesc = state->ExternalRuntime.GetDeviceDesc();
	state->Thread.emplace(window, deviceDesc, tasks, bUiRenderPackets);
	auto result = std::unique_ptr<Renderer>(new Renderer(std::move(state)));
	return result;
}

Renderer::Renderer(std::unique_ptr<RendererFacadeState> state) noexcept :
	m_state(std::move(state))
{
}

Renderer::~Renderer() noexcept = default;

void Renderer::SubmitViewportRenderRequest(ViewportRenderRequest request) noexcept
{
	m_state->Thread->SubmitViewportRequest(request);
}

ViewportPresentationSnapshot Renderer::GetViewportPresentation() const
{
	auto viewportPresentation = m_state->Thread->GetViewportPresentation();
	return viewportPresentation;
}

ConsoleVariableControlResult Renderer::ExecuteConsoleVariables(ConsoleVariableControlRequest request)
{
	auto executeConsoleVariables = m_state->Thread->ExecuteConsoleVariables(std::move(request));
	return executeConsoleVariables;
}

void Renderer::ReloadShaders()
{
	m_state->Thread->ReloadShaders();
}

void Renderer::SubmitRenderFrame(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta) noexcept
{
	m_state->Thread->StageFrameSubmission(std::move(submission), unscaledDelta);
}

void Renderer::SubmitUiRenderPacket(UiRenderPacket packet) noexcept
{
	m_state->Thread->StageUiRenderPacket(std::move(packet));
}

void Renderer::BeginSimulationFrame(std::uint64_t frameId) noexcept
{
	m_state->ExternalRuntime.BeginSimulationFrame(frameId);
}

void Renderer::EndSimulationFrame(std::uint64_t frameId) noexcept
{
	m_state->ExternalRuntime.EndSimulationFrame(frameId);
}

std::future<RhiTextureReadbackResult> Renderer::RequestViewportCapture()
{
	auto requestViewportCapture = m_state->Thread->RequestViewportCapture();
	return requestViewportCapture;
}

void Renderer::OnRender() noexcept
{
	m_state->Thread->RenderFrame();
}

ExternalCaptureSnapshot Renderer::ObserveExternalCapture() const
{
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const RhiExternalCapture* capture = m_state->ExternalRuntime.GetDeviceDesc().ExternalCapture;
	const auto observeExternalCapture = capture ? capture->Observe() : ExternalCaptureSnapshot{};
	return observeExternalCapture;
#else
	return {};
#endif
}

void Renderer::RequestExternalCapture(std::uint64_t viewportGeneration) noexcept
{
	m_state->Thread->RequestExternalCapture(viewportGeneration);
}
