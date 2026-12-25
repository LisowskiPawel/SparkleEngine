#include "Device/RenderDeviceBackendFactory.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

#include "D3D12/Device/D3D12DynamicRhi.h"
#include "D3D12/Commands/D3D12CommandRecordingContext.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Presentation/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Resources/D3D12ResourceService.h"

class D3D12DeviceResources final : public RhiDeviceResources
{
public:
	D3D12DeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
	~D3D12DeviceResources() noexcept override;

private:
	DynamicRhi& GetDynamicRhi() noexcept override;
	const DynamicRhi& GetDynamicRhi() const noexcept override;
	void SettleNativeDevice() noexcept override;
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	void* GetExternalCaptureRoot() noexcept override;
	#endif
	void ResizeNativeSwapChain() noexcept override;
	bool BeginNativeFrame(std::uint64_t frameId) noexcept override;
	void PrepareCommandRecording() noexcept override;
	RhiCommandRecordingLease AcquireCommandRecordingLease(RhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept override;
	RhiSubmissionToken SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept override;
	void QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept override;
	bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept override;
	RhiSubmissionToken GetLastSubmittedToken(RhiQueueType queueType) const noexcept override;
	void SubmitNativeFrame(std::uint64_t frameId) noexcept override;
	void AdvanceFrameInFlight() noexcept override;

	void BeginFrameRecording() noexcept;
	void WaitForAsyncQueues() noexcept;
	void PresentFrame(std::uint64_t frameId) noexcept;
	void DrainPresentationQueue() noexcept;

	D3D12Device m_device;
	D3D12DescriptorHeaps m_descriptorHeaps;
	D3D12SwapChain m_swapChain;
	D3D12DynamicRhi m_rhi;
	D3D12CommandRecordingContext m_commandRecordingContext;
	std::uint32_t m_currentFrameIndex = 0;
};

std::unique_ptr<RhiDeviceResources> CreateD3D12DeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept
{
	return std::make_unique<D3D12DeviceResources>(window, presentationConfiguration, interposerHooks);
}

D3D12DeviceResources::D3D12DeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept :
	m_device(interposerHooks),
	m_descriptorHeaps(m_device),
	m_swapChain(m_device, window, m_descriptorHeaps, presentationConfiguration),
	m_rhi(m_device, m_device.GetMemoryAllocator(), m_descriptorHeaps, m_swapChain),
	m_commandRecordingContext(m_device, m_rhi, m_swapChain.GetMaximumFramesInFlight())
{
}

D3D12DeviceResources::~D3D12DeviceResources() noexcept
{
	AssertOwner();
	DiscardCurrentGraphicsRecording();
	// Streamline shutdown requires the native swap chain and device to remain alive.
	m_device.ShutdownInterposer();
}

DynamicRhi& D3D12DeviceResources::GetDynamicRhi() noexcept
{
	AssertOwner();
	return m_rhi;
}

const DynamicRhi& D3D12DeviceResources::GetDynamicRhi() const noexcept
{
	AssertOwner();
	return m_rhi;
}

void D3D12DeviceResources::SettleNativeDevice() noexcept
{
	m_rhi.WaitForIdle();
	m_device.GetMemoryAllocator().ClearRecordingReadView();
}

void D3D12DeviceResources::ResizeNativeSwapChain() noexcept
{
	DrainPresentationQueue();
	m_swapChain.Resize();
}

void D3D12DeviceResources::DrainPresentationQueue() noexcept
{
	// Frame submission is signaled before Present. This boundary also retires presentation and interposer work
	// before ResizeBuffers releases the current back buffers.
	const RhiSubmissionToken presentationToken = m_device.SignalQueue(RhiQueueType::Graphics);
	m_device.WaitForSubmission(presentationToken);
}

bool D3D12DeviceResources::BeginNativeFrame(std::uint64_t frameId) noexcept
{
	m_swapChain.WaitForPresentationSlot();
	m_device.GetMemoryAllocator().SetCurrentFrameIndex(static_cast<std::uint32_t>(frameId));
	m_device.NotifyFrameLatencyMarker(RhiFrameLatencyMarker::RenderSubmitStart, frameId);
	BeginFrameRecording();
	return true;
}

void D3D12DeviceResources::BeginFrameRecording() noexcept
{
	m_device.SetCurrentFrameIndex(m_currentFrameIndex);
	m_commandRecordingContext.BeginFrame(m_currentFrameIndex);
	RetireFrameDescriptors(m_currentFrameIndex);
	static_cast<D3D12ResourceService&>(m_rhi.GetResourceService()).DrainCompletedResourceReleases();
	(void) BeginCurrentGraphicsCommandList();
}

void D3D12DeviceResources::PrepareCommandRecording() noexcept
{
	AssertOwner();
	m_device.GetMemoryAllocator().PublishRecordingReadView();
}

RhiCommandRecordingLease D3D12DeviceResources::AcquireCommandRecordingLease(RhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept
{
	AssertOwner();
	return m_commandRecordingContext.Acquire(queueType, m_device.GetCurrentFrameIndex(), owner);
}

RhiSubmissionToken D3D12DeviceResources::SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept
{
	AssertOwner();
	return m_commandRecordingContext.SubmitBatch(leases, waits);
}

void D3D12DeviceResources::QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	AssertOwner();
	m_device.QueueWait(waitQueue, executionToken);
}

bool D3D12DeviceResources::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	AssertOwner();
	return m_device.IsSubmissionComplete(token);
}

RhiSubmissionToken D3D12DeviceResources::GetLastSubmittedToken(RhiQueueType queueType) const noexcept
{
	AssertOwner();
	return m_device.GetLastSubmittedToken(queueType);
}

void D3D12DeviceResources::SubmitNativeFrame(std::uint64_t frameId) noexcept
{
	WaitForAsyncQueues();
	(void) SubmitCurrentGraphicsCommandList();
	m_device.NotifyFrameLatencyMarker(RhiFrameLatencyMarker::RenderSubmitEnd, frameId);
	PresentFrame(frameId);
}

void D3D12DeviceResources::WaitForAsyncQueues() noexcept
{
	for (const RhiQueueType queueType : {RhiQueueType::Compute, RhiQueueType::Copy})
	{
		m_device.QueueWait(RhiQueueType::Graphics, m_device.GetLastSubmittedToken(queueType));
	}
}

void D3D12DeviceResources::PresentFrame(std::uint64_t frameId) noexcept
{
	m_device.NotifyFrameLatencyMarker(RhiFrameLatencyMarker::PresentStart, frameId);
	m_swapChain.Present();
	m_device.NotifyFrameLatencyMarker(RhiFrameLatencyMarker::PresentEnd, frameId);
}

void D3D12DeviceResources::AdvanceFrameInFlight() noexcept
{
	AssertOwner();
	m_swapChain.UpdateCurrentBackBufferIndex();
	m_currentFrameIndex = (m_currentFrameIndex + 1u) % m_swapChain.GetMaximumFramesInFlight();
}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
void* D3D12DeviceResources::GetExternalCaptureRoot() noexcept
{
	return m_device.GetNativeDevice().Get();
}
#endif
