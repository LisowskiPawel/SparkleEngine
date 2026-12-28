// The game thread's side of the render thread: handing over frames and making requests of it.

#include "PCH.h"
#include "Concurrency/RenderThread.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Platform/Public/Window/Window.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
  #include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderThreadLogger, "Renderer.RenderThread");

RenderThread::RenderThread(Window& window, RhiDeviceDesc deviceDesc, const TaskLanes& tasks, bool bUiRenderPackets) :
	m_window(&window),
	m_deviceDesc(deviceDesc),
	m_tasks(tasks),
	m_bUiRenderPackets(bUiRenderPackets)
{
	// Every frame queued or rendering holds one GPU frame slot.
	m_deviceDesc.MinimumFramesInFlight = FrameQueueCapacity;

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
	SubmitThreadCommand(RenderResizeCommand{});
}

void RenderThread::SubmitThreadCommand(RenderThreadCommand command)
{
	m_producerOwner.AssertAccess();
	if (!m_threadCommandQueue.WaitPush(std::move(command)))
	{
		Diagnostics::Fatal(g_renderThreadLogger, __FILE__, __LINE__, "Render-thread command queue rejected submission after closing.");
	}
}

void RenderThread::SubmitViewportRequest(ViewportRenderRequest request)
{
	SubmitThreadCommand(RenderViewportCommand{std::move(request)});
}

void RenderThread::ReloadShaders()
{
	std::promise<void> completion;
	auto result = completion.get_future();
	SubmitThreadCommand(RenderReloadShadersCommand{std::move(completion)});
	result.get();
}

ConsoleVariableControlResult RenderThread::ExecuteConsoleVariables(ConsoleVariableControlRequest request)
{
	std::promise<ConsoleVariableControlResult> completion;
	auto result = completion.get_future();
	SubmitThreadCommand(RenderCVarCommand{std::move(request), std::move(completion)});

	try
	{
		return result.get();
	}
	catch (const std::exception& error)
	{
		return {.Error = error.what()};
	}
}

std::future<RhiTextureReadbackResult> RenderThread::RequestViewportCapture()
{
	m_producerOwner.AssertAccess();
	std::promise<RhiTextureReadbackResult> completion;
	auto result = completion.get_future();
	const RenderThreadCommandAdmission admission = m_threadCommandQueue.TryPush(RenderCaptureCommand{std::move(completion)});
	if (admission != RenderThreadCommandAdmission::Accepted)
	{
		const char* reason = admission == RenderThreadCommandAdmission::Full ? "Render request capacity is full." : "Render owner is closed.";
		throw Diagnostics::Error(reason);
	}
	return result;
}

void RenderThread::RequestExternalCapture([[maybe_unused]] std::uint64_t viewportGeneration) noexcept
{
	m_producerOwner.AssertAccess();
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	RhiExternalCapture* const capture = m_deviceDesc.ExternalCapture;
	const std::uint64_t id = capture ? capture->Reserve(viewportGeneration) : 0;
	if (id != 0 && m_threadCommandQueue.TryPush(RenderExternalCaptureCommand{id}) != RenderThreadCommandAdmission::Accepted)
	{
		capture->Reject(id, "Render command queue rejected capture admission.");
	}
#endif
}
