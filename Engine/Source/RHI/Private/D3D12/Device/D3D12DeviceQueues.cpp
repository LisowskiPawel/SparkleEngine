#include "PCH.h"

#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Commands/D3D12CommandQueue.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12RhiLogger, "RHI.D3D12");

void D3D12Device::CreateCommandQueues()
{
	ComPtr<ID3D12CommandQueue> nativeGraphicsQueue = CreateInterposerGraphicsQueue();

	D3D12DebugLayer* crashDiagnostics = nullptr;
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	crashDiagnostics = m_debugMessenger.get();
	#endif
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const RhiQueueType queueType = static_cast<RhiQueueType>(queueIndex);
		ComPtr<ID3D12CommandQueue> nativeQueue = queueType == RhiQueueType::Graphics ? std::move(nativeGraphicsQueue) : ComPtr<ID3D12CommandQueue>{};
		m_queues[queueIndex] = std::make_unique<D3D12CommandQueue>(*m_device.Get(), queueType, std::move(nativeQueue), crashDiagnostics);
	}
}

const ComPtr<ID3D12CommandQueue>& D3D12Device::GetCommandQueue() const noexcept
{
	return GetCommandQueue(RhiQueueType::Graphics);
}

const ComPtr<ID3D12CommandQueue>& D3D12Device::GetCommandQueue(RhiQueueType queueType) const noexcept
{
	return m_queues[RhiQueueTypeToIndex(queueType)]->GetNativeQueue();
}

ID3D12CommandQueue* D3D12Device::GetPresentationCommandQueue() const noexcept
{
	return m_externalCommandQueue != nullptr ? m_externalCommandQueue.Get() : GetCommandQueue().Get();
}

RhiSubmissionToken D3D12Device::SubmitCommandLists(RhiQueueType queueType, std::span<ID3D12CommandList* const> commandLists, const RhiSubmissionState& dependencies) noexcept
{
	if (!IsRhiQueueTypeValid(queueType))
	{
		Diagnostics::Fatal(g_d3d12RhiLogger, __FILE__, __LINE__, "Command submission rejected an invalid queue type");
		return {};
	}

	std::array<D3D12QueueWait, RhiQueueTypeCount> waits{};
	std::size_t waitCount = 0;
	for (std::size_t waitQueueIndex = 0; waitQueueIndex < RhiQueueTypeCount; ++waitQueueIndex)
	{
		const RhiQueueType waitQueue = static_cast<RhiQueueType>(waitQueueIndex);
		const RhiSubmissionToken token = dependencies.GetToken(waitQueue);
		if (waitQueue != queueType && token.Value != 0)
		{
			waits[waitCount++] = D3D12QueueWait{.ProducerQueue = m_queues[waitQueueIndex].get(), .SubmissionValue = token.Value};
		}
	}
	return m_queues[RhiQueueTypeToIndex(queueType)]->Submit(commandLists, std::span<const D3D12QueueWait>(waits.data(), waitCount));
}

RhiSubmissionToken D3D12Device::SignalQueue(RhiQueueType queueType) noexcept
{
	if (!IsRhiQueueTypeValid(queueType))
	{
		Diagnostics::Fatal(g_d3d12RhiLogger, __FILE__, __LINE__, "Queue signal rejected an invalid queue type");
		return {};
	}

	return m_queues[RhiQueueTypeToIndex(queueType)]->Signal();
}

void D3D12Device::QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	if (!IsRhiQueueTypeValid(waitQueue) || !executionToken.IsValid() || waitQueue == executionToken.Queue)
	{
		return;
	}

	m_queues[RhiQueueTypeToIndex(waitQueue)]->WaitFor(*m_queues[RhiQueueTypeToIndex(executionToken.Queue)], executionToken.Value);
}

void D3D12Device::WaitForSubmission(RhiSubmissionToken token) noexcept
{
	if (!token.IsValid())
	{
		return;
	}

	m_queues[RhiQueueTypeToIndex(token.Queue)]->WaitForSubmission(token.Value);
}

bool D3D12Device::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	if (!token.IsValid())
	{
		return true;
	}

	return m_queues[RhiQueueTypeToIndex(token.Queue)]->IsSubmissionComplete(token.Value);
}

RhiSubmissionToken D3D12Device::GetLastSubmittedToken(RhiQueueType queueType) const noexcept
{
	if (!IsRhiQueueTypeValid(queueType))
	{
		return {};
	}
	return m_queues[RhiQueueTypeToIndex(queueType)]->GetLastSubmittedToken();
}

std::uint64_t D3D12Device::GetCompletedSubmissionValue(RhiQueueType queueType) const noexcept
{
	if (!IsRhiQueueTypeValid(queueType))
	{
		return 0;
	}
	return m_queues[RhiQueueTypeToIndex(queueType)]->GetCompletedSubmissionValue();
}

void D3D12Device::WaitForIdle() noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		m_queues[queueIndex]->WaitForIdle();
	}
}
