// One D3D12 queue with the fence that numbers its submissions.

#include "D3D12/Commands/D3D12CommandQueue.h"

#include "Core/Public/Strings/StringUtils.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12Result.h"

#include <chrono>
#include <format>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12QueueLogger, "RHI.D3D12.Queue");

#if SPARKLE_BUILD_SHIPPING
static constexpr DWORD kGpuWaitTimeoutMilliseconds = INFINITE;
#else
static constexpr DWORD kGpuWaitTimeoutMilliseconds = 30'000;
#endif

D3D12CommandQueue::D3D12CommandQueue(D3D12Device& device, RhiQueueType queueType, ComPtr<ID3D12CommandQueue> nativeQueue) noexcept :
	CommandQueue(queueType),
	m_device(device),
	m_queue(std::move(nativeQueue))
{
	ID3D12Device& nativeDevice = *device.GetNativeDevice().Get();
	const bool bMissingQueue = m_queue == nullptr;
	if (bMissingQueue)
	{
		const D3D12_COMMAND_QUEUE_DESC queueDesc{.Type = GetNativeCommandListType(queueType), .Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL};
		const HRESULT queueResult = nativeDevice.CreateCommandQueue(&queueDesc, IID_PPV_ARGS(m_queue.ReleaseAndGetAddressOf()));
		D3D12Result::RequireSuccess(queueResult, "ID3D12Device::CreateCommandQueue", g_d3d12QueueLogger);
	}

	const HRESULT fenceResult = nativeDevice.CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(m_fence.ReleaseAndGetAddressOf()));
	D3D12Result::RequireSuccess(fenceResult, "ID3D12Device::CreateFence", g_d3d12QueueLogger);
	m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	const bool bMissingFenceEvent = m_fenceEvent == nullptr;
	if (bMissingFenceEvent)
	{
		Diagnostics::Fatal(g_d3d12QueueLogger, __FILE__, __LINE__, "Failed to create command queue fence event");
	}

	const auto queueTypeText = RhiQueueTypeToString(queueType);
	const auto queueTypeName = Strings::ToWide(queueTypeText);
	const std::wstring queueName = std::format(L"Sparkle {} Command Queue", queueTypeName);
	const std::wstring fenceName = std::format(L"Sparkle {} Command Queue Fence", queueTypeName);
	m_queue->SetName(queueName.c_str());
	m_fence->SetName(fenceName.c_str());
}

D3D12CommandQueue::~D3D12CommandQueue() noexcept
{
	AssertOwner();
	CloseHandle(m_fenceEvent);
}

D3D12_COMMAND_LIST_TYPE D3D12CommandQueue::GetNativeCommandListType(RhiQueueType queueType) noexcept
{
	switch (queueType)
	{
		case RhiQueueType::Graphics:
			return D3D12_COMMAND_LIST_TYPE_DIRECT;
		case RhiQueueType::Compute:
			return D3D12_COMMAND_LIST_TYPE_COMPUTE;
		case RhiQueueType::Copy:
			return D3D12_COMMAND_LIST_TYPE_COPY;
		case RhiQueueType::Count:
			break;
	}

	Diagnostics::Fatal(g_d3d12QueueLogger, __FILE__, __LINE__, "Invalid RHI queue type");
}

void D3D12CommandQueue::RequireSuccess(HRESULT result, std::string_view operation, std::source_location caller) const noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_device.ObserveGpuCrash(result);
#endif

	D3D12Result::RequireSuccess(result, operation, g_d3d12QueueLogger, caller);
}

void D3D12CommandQueue::SubmitNative(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits, std::uint64_t submissionValue) noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto producerType = static_cast<RhiQueueType>(queueIndex);
		const RhiSubmissionToken token = waits.GetToken(producerType);
		const bool bCrossQueueWait = token.IsValid() && producerType != GetQueueType();
		if (bCrossQueueWait)
		{
			ID3D12Fence* const producerFence = m_device.GetCommandQueue(producerType).m_fence.Get();
			const HRESULT waitResult = m_queue->Wait(producerFence, token.Value);
			RequireSuccess(waitResult, "ID3D12CommandQueue::Wait");
		}
	}

	std::vector<ID3D12CommandList*> nativeLists;
	const auto commandListCount = commandLists.size();
	nativeLists.reserve(commandListCount);
	for (const NativeGraphicsCommandListHandle commandList : commandLists)
	{
		const auto graphicsList = D3D12TypeConversions::ToGraphicsCommandList(commandList);
		nativeLists.push_back(graphicsList);
	}

	auto* const nativeListsData = nativeLists.data();
	m_queue->ExecuteCommandLists(static_cast<UINT>(nativeLists.size()), nativeListsData);
	Signal(submissionValue);
}

void D3D12CommandQueue::Signal(std::uint64_t submissionValue) noexcept
{
	const auto fenceHandle = m_fence.Get();
	const HRESULT signalResult = m_queue->Signal(fenceHandle, submissionValue);
	RequireSuccess(signalResult, "ID3D12CommandQueue::Signal");
}

void D3D12CommandQueue::WaitForNativeSubmission(std::uint64_t submissionValue) noexcept
{
	const HRESULT eventResult = m_fence->SetEventOnCompletion(submissionValue, m_fenceEvent);
	RequireSuccess(eventResult, "ID3D12Fence::SetEventOnCompletion");

	const auto waitStart = std::chrono::steady_clock::now();
	const DWORD waitResult = WaitForSingleObject(m_fenceEvent, kGpuWaitTimeoutMilliseconds);
	const bool bWaitResultDiffers = waitResult != WAIT_OBJECT_0;
	if (bWaitResultDiffers)
	{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		m_device.ObserveGpuCrash(DXGI_ERROR_DEVICE_REMOVED);
#endif

		const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - waitStart);

		const auto queueType = GetQueueType();
		const auto queueName = RhiQueueTypeToString(queueType);
		const auto elapsedCount = elapsed.count();
		const auto failureMessage = std::format("D3D12 {} queue CPU wait failed for submission {} after {} ms (wait result 0x{:08X}).", queueName, submissionValue, elapsedCount, waitResult);

		Diagnostics::Fatal(g_d3d12QueueLogger, __FILE__, __LINE__, failureMessage);
	}
}

void D3D12CommandQueue::WaitForIdle() noexcept
{
	AssertOwner();
	const std::uint64_t idleValue = GetLastSubmittedToken().Value + 1;
	Signal(idleValue);
	RecordSubmission(idleValue);
	WaitForSubmission(idleValue);
}

std::uint64_t D3D12CommandQueue::GetCompletedSubmissionValue() const noexcept
{
	AssertOwner();
	const std::uint64_t value = m_fence->GetCompletedValue();
	const bool bDeviceRemoved = value == UINT64_MAX;
	if (bDeviceRemoved)
	{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		m_device.ObserveGpuCrash(DXGI_ERROR_DEVICE_REMOVED);
#endif

		Diagnostics::Fatal(g_d3d12QueueLogger, __FILE__, __LINE__, "D3D12 fence reported device removal (UINT64_MAX), not completed work.");
	}

	return value;
}
