#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Concurrency/Coordinator/RendererExecutionContext.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderCoordinatorLogger, "Renderer.Coordinator");

void RenderCoordinator::StartRenderThread(RendererExecutionConfig config)
{
	m_renderThread = std::thread([this, config] { RenderThreadMain(config); });

	{
		std::unique_lock lock(m_startMutex);
		m_startedCondition.wait(lock, [this] { return m_bStartReported; });
		if (!m_startFailure)
		{
			return;
		}
	}
	m_renderThread.join();
	std::rethrow_exception(m_startFailure);
}

void RenderCoordinator::RenderThreadMain(const RendererExecutionConfig& config)
{
	Threading::SetCurrentThreadRole(L"Sparkle.RenderThread");
	// Keep the context alive through cancellation of queued work, including on failure.
	std::optional<RendererExecutionContext> context;
	try
	{
		context.emplace(*m_window, m_deviceLaunch, config);
		PublishReadState(*context);
		ReportRenderThreadStart({});
		ProcessRenderThreadCommands(*context);
	}
	catch (const std::exception& exception)
	{
		if (!ReportRenderThreadStart(std::current_exception()))
		{
			SPDLOG_ERROR("RenderThread terminated after an exception: {}", exception.what());
		}
	}
	catch (...)
	{
		SPDLOG_ERROR("RenderThread terminated after an unknown exception.");
		ReportRenderThreadStart(std::current_exception());
	}

	SettleAbandonedWork();
}

bool RenderCoordinator::ReportRenderThreadStart(std::exception_ptr failure)
{
	{
		std::lock_guard lock(m_startMutex);
		if (m_bStartReported)
		{
			return false;
		}
		m_startFailure = std::move(failure);
		m_bStartReported = true;
	}
	m_startedCondition.notify_one();
	return true;
}

void RenderCoordinator::ProcessRenderThreadCommands(RendererExecutionContext& context)
{
	while (std::optional<RenderThreadCommand> command = m_threadCommandQueue.WaitPop())
	{
		ProcessCommand(context, std::move(*command));
	}
}

void RenderCoordinator::ProcessCommand(RendererExecutionContext& context, RenderThreadCommand command)
{
	if (command.SequenceNumber <= m_lastConsumedThreadCommandSequence)
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render-thread command sequence was consumed more than once or out of order.");
	}
	m_lastConsumedThreadCommandSequence = command.SequenceNumber;
	if (const auto* frame = std::get_if<RenderFrameReadyCommand>(&command.Payload))
	{
		ExecuteFrame(context, frame->Ticket);
	}
	else
	{
		context.ExecuteControl(std::move(std::get<RendererExecutionControl>(command.Payload)));
		PublishReadState(context);
	}
}

void RenderCoordinator::ExecuteFrame(RendererExecutionContext& context, RenderFrameQueueTicket ticket)
{
	RenderExecutionRequest request;
	if (!m_frameQueue.Consume(ticket, request))
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render frame queue rejected a queued frame ticket.");
	}
	context.ExecuteFrame(std::move(request));
	PublishReadState(context);
	if (!m_frameQueue.Retire(ticket))
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render frame queue rejected retirement for the frame being rendered.");
	}
}

void RenderCoordinator::SettleAbandonedWork() noexcept
{
	CancelPendingControls();
	m_frameQueue.SettleAll();
	FailOutstandingViewportCaptures();
}
