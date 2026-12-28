// The render thread's own lifetime, from start-up to a shutdown that leaves no request unanswered.

#include "PCH.h"
#include "Concurrency/RenderThread.h"

#include "Concurrency/RenderThreadCommandExecutor.h"
#include "Core/Public/Diagnostics/Error.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
  #include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif

void RenderThread::StartRenderThread()
{
	std::promise<void> started;
	auto startResult = started.get_future();
	m_renderThread = std::thread([this, started = std::move(started)]() mutable { RenderThreadMain(std::move(started)); });

	try
	{
		startResult.get();
	}
	catch (...)
	{
		m_renderThread.join();
		throw;
	}
}

void RenderThread::RenderThreadMain(std::promise<void> started)
{
	Threading::SetCurrentThreadRole(L"Sparkle.RenderThread");

	// The executor outlives the cancellation of queued work, including on failure.
	std::optional<RenderThreadCommandExecutor> executor;
	try
	{
		executor.emplace(*m_window, m_deviceDesc, m_tasks, m_bUiRenderPackets);
		HandOverViewportResults(*executor);
	}
	catch (...)
	{
		SettleAbandonedWork();
		const auto startupFailure = std::current_exception();
		started.set_exception(startupFailure);
		return;
	}

	started.set_value();

	try
	{
		ProcessRenderThreadCommands(*executor);
	}
	catch (const std::exception& exception)
	{
		SPDLOG_ERROR("RenderThread terminated after an exception: {}", exception.what());
	}

	SettleAbandonedWork();
}

void RenderThread::ProcessRenderThreadCommands(RenderThreadCommandExecutor& executor)
{
	while (std::optional<RenderThreadCommand> command = m_threadCommandQueue.WaitPop())
	{
		const bool bFrame = std::holds_alternative<RenderFrameCommand>(*command);
		executor.Execute(std::move(*command));
		HandOverViewportResults(executor);
		if (bFrame)
		{
			m_frameSlots.release();
		}
	}
}

void RenderThread::SettleAbandonedWork() noexcept
{
	m_threadCommandQueue.Close();

	// A producer waiting for a frame slot must reach the closed queue instead of a stopped thread.
	m_frameSlots.release(FrameQueueCapacity);

	const std::exception_ptr stopped = std::make_exception_ptr(Diagnostics::Error("RenderThread stopped before the render command completed."));
	for (RenderThreadCommand& command : m_threadCommandQueue.Drain())
	{
		auto* reload = std::get_if<RenderReloadShadersCommand>(&command);
		const bool bReload = reload != nullptr;
		if (bReload)
		{
			reload->Completion.set_exception(stopped);
			continue;
		}

		auto* capture = std::get_if<RenderCaptureCommand>(&command);
		const bool bCapture = capture != nullptr;
		if (bCapture)
		{
			capture->Completion.set_exception(stopped);
			continue;
		}

		auto* variables = std::get_if<RenderCVarCommand>(&command);
		const bool bUpdateVariables = variables != nullptr;
		if (bUpdateVariables)
		{
			variables->Completion.set_exception(stopped);
			continue;
		}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
		auto* externalCapture = std::get_if<RenderExternalCaptureCommand>(&command);
		const bool bExternalCapture = externalCapture != nullptr;
		if (bExternalCapture)
		{
			m_deviceDesc.ExternalCapture->Reject(externalCapture->RequestId, "Render owner stopped before capture began.");
		}
#endif
	}
}

void RenderThread::HandOverViewportResults(RenderThreadCommandExecutor& executor)
{
	{
		std::lock_guard lock(m_viewportPresentationMutex);
		m_viewportPresentation = executor.GetViewportPresentation();
	}

	executor.CompleteViewportCapture();
}

ViewportPresentationSnapshot RenderThread::GetViewportPresentation() const
{
	m_producerOwner.AssertAccess();
	std::lock_guard lock(m_viewportPresentationMutex);
	return m_viewportPresentation;
}
