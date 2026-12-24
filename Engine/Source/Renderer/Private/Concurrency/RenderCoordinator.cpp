#include "PCH.h"
#include "Concurrency/RenderCoordinator.h"

#include "Platform/Public/Window/Window.h"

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
	m_renderThread.join();
}

void RenderCoordinator::StageFrameSubmission(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta)
{
	m_producerOwner.AssertAccess();
	if (m_pendingFrame)
	{
		RenderFrame();
	}

	m_pendingFrame.emplace(RenderFrameCommand{.Submission = std::move(submission), .UnscaledDelta = unscaledDelta});
}

void RenderCoordinator::StageUiRenderPacket(UiRenderPacket packet)
{
	m_producerOwner.AssertAccess();
	m_pendingUi = std::move(packet);
}

void RenderCoordinator::RenderFrame()
{
	m_producerOwner.AssertAccess();
	if (!m_pendingFrame)
	{
		return;
	}

	if (m_pendingUi)
	{
		m_pendingFrame->Ui = std::move(*m_pendingUi);
		m_pendingUi.reset();
	}

	m_frameSlots.acquire();
	SubmitThreadCommand(std::move(*m_pendingFrame));
	m_pendingFrame.reset();
}

void RenderCoordinator::SubmitResize()
{
	SubmitThreadCommand(RenderResizeCommand{{m_window->GetWidth(), m_window->GetHeight()}, m_window->IsMinimized()});
}

void RenderCoordinator::SubmitThreadCommand(RenderThreadCommand command)
{
	m_producerOwner.AssertAccess();
	if (!m_threadCommandQueue.WaitPush(std::move(command)))
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render-thread command queue rejected submission after closing.");
	}
}
