// The per-frame hand-off from the game thread to the render thread.

#include "PCH.h"
#include "Concurrency/RenderThread.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Platform/Public/Window/Window.h"
#include "RHI/Public/Device/RhiCVars.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderThreadLogger, "Renderer.Coordinator");

RenderThread::RenderThread(Window& window, RhiDeviceDesc deviceLaunch, const TaskLanes& tasks, bool bUiRenderPackets) :
	m_window(&window),
	m_deviceLaunch(deviceLaunch),
	m_tasks(tasks),
	m_bUiRenderPackets(bUiRenderPackets)
{
	if (CVarMaximumFramesInFlight.Get() < FrameQueueCapacity)
	{
		throw Diagnostics::Error("r.MaximumFramesInFlight must provide at least two GPU frame slots for the renderer's bounded CPU handoff.");
	}

	m_resizeHandle = window.OnResized.Subscribe([this] { SubmitResize(); });
	SubmitResize();
	StartRenderThread();
}

RenderThread::~RenderThread() noexcept
{
	m_producerOwner.AssertAccess();
	m_resizeHandle.reset();
	m_threadCommandQueue.Close();
	m_renderThread.join();
}

void RenderThread::StageFrameSubmission(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta)
{
	m_producerOwner.AssertAccess();
	if (m_pendingFrame)
	{
		RenderFrame();
	}

	m_pendingFrame.emplace(RenderFrameCommand{.Submission = std::move(submission), .UnscaledDelta = unscaledDelta});
}

void RenderThread::StageUiRenderPacket(UiRenderPacket packet)
{
	m_producerOwner.AssertAccess();
	m_pendingUi = std::move(packet);
}

void RenderThread::RenderFrame()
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

void RenderThread::SubmitResize()
{
	SubmitThreadCommand(RenderResizeCommand{{m_window->GetWidth(), m_window->GetHeight()}, m_window->IsMinimized()});
}

void RenderThread::SubmitThreadCommand(RenderThreadCommand command)
{
	m_producerOwner.AssertAccess();
	if (!m_threadCommandQueue.WaitPush(std::move(command)))
	{
		Diagnostics::Fatal(g_renderThreadLogger, __FILE__, __LINE__, "Render-thread command queue rejected submission after closing.");
	}
}
