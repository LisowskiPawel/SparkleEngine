// Creates the three D3D12 queues of the device and gives access to them.

#include "D3D12/Device/D3D12Device.h"

#include "D3D12/Commands/D3D12CommandQueue.h"

void D3D12Device::CreateCommandQueues()
{
	ComPtr<ID3D12CommandQueue> nativeGraphicsQueue = CreateInterposerGraphicsQueue();
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const RhiQueueType queueType = static_cast<RhiQueueType>(queueIndex);
		ComPtr<ID3D12CommandQueue> nativeQueue = queueType == RhiQueueType::Graphics ? std::move(nativeGraphicsQueue) : ComPtr<ID3D12CommandQueue>{};
		m_queues[queueIndex] = std::make_unique<D3D12CommandQueue>(*this, queueType, std::move(nativeQueue));
	}
}

D3D12CommandQueue& D3D12Device::GetCommandQueue(RhiQueueType queueType) const noexcept
{
	auto& commandQueue = static_cast<D3D12CommandQueue&>(*m_queues[RhiQueueTypeToIndex(queueType)]);
	return commandQueue;
}

ID3D12CommandQueue* D3D12Device::GetPresentationCommandQueue() const noexcept
{
	const auto presentationCommandQueue = m_externalCommandQueue != nullptr ? m_externalCommandQueue.Get() : GetCommandQueue(RhiQueueType::Graphics).GetNativeQueue().Get();
	return presentationCommandQueue;
}
