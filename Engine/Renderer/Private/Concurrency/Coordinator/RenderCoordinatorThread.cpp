#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Concurrency/Coordinator/RendererExecutionContext.h"
#include "Core/Public/Diagnostics/Error.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif

void RenderCoordinator::StartRenderThread(RendererExecutionConfig config)
{
	std::promise<void> started;
	auto startResult = started.get_future();
	m_renderThread = std::thread([this, config, started = std::move(started)]() mutable { RenderThreadMain(config, std::move(started)); });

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

void RenderCoordinator::RenderThreadMain(const RendererExecutionConfig& config, std::promise<void> started)
{
	Threading::SetCurrentThreadRole(L"Sparkle.RenderThread");
	// Keep the context alive through cancellation of queued work, including on failure.
	std::optional<RendererExecutionContext> context;
	try
	{
		context.emplace(*m_window, m_deviceLaunch, config);
		PublishReadState(*context);
	}
	catch (...)
	{
		SettleAbandonedWork();
		started.set_exception(std::current_exception());
		return;
	}
	started.set_value();

	try
	{
		ProcessRenderThreadCommands(*context);
	}
	catch (const std::exception& exception)
	{
		SPDLOG_ERROR("RenderThread terminated after an exception: {}", exception.what());
	}
	SettleAbandonedWork();
}

void RenderCoordinator::ProcessRenderThreadCommands(RendererExecutionContext& context)
{
	while (std::optional<RenderThreadCommand> command = m_threadCommandQueue.WaitPop())
	{
		const bool bFrame = std::holds_alternative<RenderFrameCommand>(*command);
		context.Execute(std::move(*command));
		PublishReadState(context);
		if (bFrame)
		{
			m_frameSlots.release();
		}
	}
}

void RenderCoordinator::SettleAbandonedWork() noexcept
{
	m_threadCommandQueue.Close();
	// A producer waiting for a frame slot must reach the closed queue instead of a stopped thread.
	m_frameSlots.release(RendererExecutionConfig::FrameQueueCapacity);

	for (RenderThreadCommand& command : m_threadCommandQueue.Drain())
	{
		std::visit(
			[this](auto& pending)
			{
				if constexpr (requires { pending.Completion; })
				{
					pending.Completion.set_exception(std::make_exception_ptr(Diagnostics::Error("RenderThread stopped before the render command completed.")));
				}
				#if SPARKLE_WITH_EXTERNAL_CAPTURE
				else if constexpr (std::is_same_v<std::decay_t<decltype(pending)>, RenderExternalCaptureCommand>)
				{
					m_deviceLaunch.ExternalCapture->Reject(pending.RequestId, "Render owner stopped before capture began.");
				}
				#endif
			},
			command);
	}
}

void RenderCoordinator::PublishReadState(RendererExecutionContext& context)
{
	{
		std::lock_guard lock(m_readStateMutex);
		m_publishedViewportPresentation = context.GetViewportPresentation();
	}
	context.CompleteViewportCapture();
	m_shaderGeneration.store(context.GetShaderGeneration(), std::memory_order_release);
}

ViewportPresentationSnapshot RenderCoordinator::GetViewportPresentation() const
{
	m_producerOwner.AssertAccess();
	std::lock_guard lock(m_readStateMutex);
	return m_publishedViewportPresentation;
}

std::uint64_t RenderCoordinator::GetShaderGeneration() const noexcept
{
	m_producerOwner.AssertAccess();
	return m_shaderGeneration.load(std::memory_order_acquire);
}
