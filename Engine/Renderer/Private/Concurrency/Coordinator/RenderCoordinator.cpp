#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Window/Window.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderCoordinatorLogger, "Renderer.Coordinator");

RenderCoordinator::RenderCoordinator(Window& window, RendererExecutionConfig config, RhiDeviceLaunch deviceLaunch) :
    m_window(&window),
    m_deviceLaunch(deviceLaunch)
{
	m_resizeHandle = window.OnResized.Subscribe([this] { SubmitResize(); });
	SubmitResize();
	StartRenderThread(config);
}

RenderCoordinator::~RenderCoordinator() noexcept
{
	m_producerOwner.AssertAccess();
	m_resizeHandle.reset();
	m_threadCommandQueue.Close();
	m_frameQueue.Close();
	m_renderThread.join();
}

void RenderCoordinator::StageFrameSubmission(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta)
{
	m_producerOwner.AssertAccess();
	if (m_pendingExecution)
	{
		RenderFrame();
	}

	m_pendingExecution.emplace(RenderExecutionRequest{.Submission = std::move(submission), .UnscaledDelta = unscaledDelta});
}

void RenderCoordinator::StageUiRenderPacket(UiRenderPacket packet)
{
	m_producerOwner.AssertAccess();
	m_pendingUi = std::move(packet);
}

void RenderCoordinator::SubmitRenderingSettings(EngineRenderingSettingsState settings)
{
	m_producerOwner.AssertAccess();
	SubmitThreadCommand(RendererExecutionControl{RenderSettingsChangedCommand{std::move(settings)}});
}

void RenderCoordinator::SubmitViewportRequest(ViewportRenderRequest request)
{
	m_producerOwner.AssertAccess();
	SubmitThreadCommand(RendererExecutionControl{RenderViewportCommand{std::move(request)}});
}

void RenderCoordinator::RenderFrame()
{
	m_producerOwner.AssertAccess();
	if (!m_pendingExecution)
	{
		return;
	}

	SubmitFrame();
}

RenderExecutionRequest RenderCoordinator::TakePendingExecutionRequest()
{
	auto request = std::move(*m_pendingExecution);
	if (m_pendingUi)
	{
		request.Ui = std::move(*m_pendingUi);
	}
	m_pendingExecution.reset();
	m_pendingUi.reset();
	return request;
}

void RenderCoordinator::SubmitFrame()
{
	const std::optional<RenderFrameQueueTicket> ticket = m_frameQueue.Acquire();
	if (!ticket)
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render frame queue closed while the producer was acquiring a slot.");
	}

	if (!m_frameQueue.Publish(*ticket, TakePendingExecutionRequest()))
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render frame queue rejected its producer-owned writing ticket.");
	}

	SubmitThreadCommand(RenderFrameReadyCommand{*ticket});
}

void RenderCoordinator::SubmitResize()
{
	const RenderResizeCommand command{{m_window->GetWidth(), m_window->GetHeight()}, m_window->IsMinimized()};
	SubmitThreadCommand(RendererExecutionControl{command});
}
