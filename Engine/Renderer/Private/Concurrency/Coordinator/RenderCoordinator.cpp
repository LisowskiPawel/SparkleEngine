#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Time/Timer.h"
#include "Window/Window.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderCoordinatorLogger, "Renderer.Coordinator");

RenderCoordinator::RenderCoordinator(Timer& timer, Window& window, RendererExecutionConfig config, RhiDeviceLaunch deviceLaunch) :
    m_timer(&timer),
    m_window(&window),
    m_deviceLaunch(deviceLaunch)
{
	m_resizeHandle = ScopedEventHandle(window.OnResized, window.OnResized.Add([this] { SubmitResize(); }));
	SubmitResize();
	StartRenderThread(config);
}

RenderCoordinator::~RenderCoordinator() noexcept
{
	m_producerOwner.AssertAccess();
	m_resizeHandle.Reset();
	m_threadCommandQueue.Close();
	m_frameQueue.Close();
	m_renderThread.join();
}

void RenderCoordinator::StageFrameSubmission(RenderFrameSubmission submission)
{
	m_producerOwner.AssertAccess();
	if (m_pendingSubmission)
	{
		RenderFrame();
	}

	m_pendingSubmission = std::move(submission);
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
	if (!m_pendingSubmission)
	{
		return;
	}

	SubmitFrame();
}

RenderExecutionRequest RenderCoordinator::TakePendingExecutionRequest()
{
	const TimeInfo timing = m_timer->GetTimeInfo();
	if (timing.frameIndex != m_pendingSubmission->FrameId)
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render frame submission identity does not match the application timer frame.");
	}

	RenderExecutionRequest request{.Submission = std::move(*m_pendingSubmission), .UnscaledDelta = timing.unscaledDelta, .Ui = m_pendingUi ? std::move(*m_pendingUi) : UiRenderPacket{}};

	m_pendingSubmission.reset();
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

ViewportPresentationSnapshot RenderCoordinator::GetViewportPresentation() const
{
	m_producerOwner.AssertAccess();
	std::lock_guard lock(m_readStateMutex);
	return m_publishedViewportPresentation;
}

void RenderCoordinator::SubmitResize()
{
	const RenderResizeCommand command{{m_window->GetWidth(), m_window->GetHeight()}, m_window->IsMinimized()};
	SubmitThreadCommand(RendererExecutionControl{command});
}
