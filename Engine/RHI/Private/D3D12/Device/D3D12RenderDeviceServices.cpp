#include "Platform/Public/Window/Win32WindowInterop.h"

#include "Device/RenderDeviceBackendFactory.h"
#include "Device/RenderDeviceServices.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "Diagnostics/RhiExternalCapture.h"
#endif

#include "D3D12/D3D12RenderHardwareInterface.h"
#include "D3D12/Commands/D3D12CommandRecordingContext.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/SwapChain/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorHeapManager.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Samplers/D3D12SamplerLibrary.h"

class D3D12RenderDeviceServices final : public RenderDeviceServices
{
public:
	D3D12RenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
	~D3D12RenderDeviceServices() noexcept override;

private:
	RenderHardwareInterface& GetRenderHardwareInterface() noexcept override;
	const RenderHardwareInterface& GetRenderHardwareInterface() const noexcept override;
	RhiImGuiRenderer& GetImGuiRenderer() noexcept override;
	void SettleNativeDevice() noexcept override;
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	void BindExternalCapture(RhiExternalCapture& capture) noexcept override;
	#endif
	void ResizeNativeSwapChain() noexcept override;
	bool BeginNativeFrame(std::uint64_t frameId) noexcept override;
	void PrepareCommandRecording() noexcept override;
	RenderCommandList& GetCurrentGraphicsCommandList() noexcept override;
	RenderCommandList& BeginCurrentGraphicsCommandList() noexcept override;
	RhiCommandRecordingLease AcquireCommandRecordingLease(ERhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept override;
	RhiCommandRecordingLease TakeCurrentGraphicsCommandRecordingLease() noexcept override;
	RhiSubmissionToken SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, std::span<const RhiSubmissionToken> waitTokens) noexcept override;
	void QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept override;
	bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept override;
	RhiSubmissionToken GetLastSubmittedToken(ERhiQueueType queueType) const noexcept override;
	void SubmitNativeFrame(std::uint64_t frameId) noexcept override;
	void AdvanceFrameInFlight() noexcept override;

	void BeginFrameRecording() noexcept;
	void WaitForAsyncQueues() noexcept;
	void PresentFrame(std::uint64_t frameId) noexcept;
	void DrainPresentationQueue() noexcept;

	D3D12Rhi m_rhi;
	D3D12DescriptorHeapManager m_descriptorHeapManager;
	D3D12SwapChain m_swapChain;
	D3D12RenderHardwareInterface m_renderHardwareInterface;
	D3D12CommandRecordingContext m_commandRecordingContext;
	D3D12SamplerLibrary m_samplerLibrary;
	std::uint32_t m_currentFrameIndex = 0;
};

std::unique_ptr<RenderDeviceServices> CreateD3D12RenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept
{
	return std::make_unique<D3D12RenderDeviceServices>(window, presentationConfiguration, interposerHooks);
}

D3D12RenderDeviceServices::D3D12RenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept :
	m_rhi(interposerHooks),
	m_descriptorHeapManager(m_rhi),
	m_swapChain(m_rhi, window, m_descriptorHeapManager, presentationConfiguration),
	m_renderHardwareInterface(m_rhi, m_rhi.GetMemoryAllocator(), m_descriptorHeapManager, m_swapChain),
	m_commandRecordingContext(m_rhi, m_renderHardwareInterface, m_swapChain.GetMaximumFramesInFlight()),
	m_samplerLibrary(m_rhi, m_renderHardwareInterface.GetDescriptorService())
{
	m_renderHardwareInterface.SetSamplerTableHandle(m_samplerLibrary.GetTableHandle());
}

D3D12RenderDeviceServices::~D3D12RenderDeviceServices() noexcept
{
	AssertOwner();
	// Streamline shutdown requires the native swap chain and device to remain alive.
	m_rhi.ShutdownInterposer();
}

RenderHardwareInterface& D3D12RenderDeviceServices::GetRenderHardwareInterface() noexcept
{
	AssertOwner();
	return m_renderHardwareInterface;
}

const RenderHardwareInterface& D3D12RenderDeviceServices::GetRenderHardwareInterface() const noexcept
{
	AssertOwner();
	return m_renderHardwareInterface;
}

RhiImGuiRenderer& D3D12RenderDeviceServices::GetImGuiRenderer() noexcept
{
	AssertOwner();
	return m_renderHardwareInterface.GetImGuiRenderer();
}

void D3D12RenderDeviceServices::SettleNativeDevice() noexcept
{
	m_renderHardwareInterface.WaitForIdle();
	m_rhi.GetMemoryAllocator().ClearRecordingReadView();
}

void D3D12RenderDeviceServices::ResizeNativeSwapChain() noexcept
{
	DrainPresentationQueue();
	m_swapChain.Resize();
}

void D3D12RenderDeviceServices::DrainPresentationQueue() noexcept
{
	// Frame submission is signaled before Present. This boundary also retires presentation and interposer work
	// before ResizeBuffers releases the current back buffers.
	const RhiSubmissionToken presentationToken = m_rhi.SignalQueue(ERhiQueueType::Graphics);
	m_rhi.WaitForSubmission(presentationToken);
}

bool D3D12RenderDeviceServices::BeginNativeFrame(std::uint64_t frameId) noexcept
{
	m_swapChain.WaitForPresentationSlot();
	m_rhi.GetMemoryAllocator().SetCurrentFrameIndex(static_cast<std::uint32_t>(frameId));
	m_rhi.NotifyFrameLatencyMarker(ERhiFrameLatencyMarker::RenderSubmitStart, frameId);
	BeginFrameRecording();
	return true;
}

void D3D12RenderDeviceServices::BeginFrameRecording() noexcept
{
	m_rhi.SetCurrentFrameIndex(m_currentFrameIndex);
	m_commandRecordingContext.BeginFrame(m_currentFrameIndex);
	m_renderHardwareInterface.GetResourceService().DrainCompletedResourceReleases();
	(void) BeginCurrentGraphicsCommandList();
}

void D3D12RenderDeviceServices::PrepareCommandRecording() noexcept
{
	AssertOwner();
	m_rhi.GetMemoryAllocator().PublishRecordingReadView();
}

RenderCommandList& D3D12RenderDeviceServices::GetCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	m_renderHardwareInterface.GetResourceService().DrainCompletedResourceReleases();
	return m_commandRecordingContext.GetCurrentCommandList(ERhiQueueType::Graphics, m_rhi.GetCurrentFrameIndex());
}

RenderCommandList& D3D12RenderDeviceServices::BeginCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	return m_commandRecordingContext.BeginCurrentGraphicsCommandList(m_rhi.GetCurrentFrameIndex());
}

RhiCommandRecordingLease D3D12RenderDeviceServices::AcquireCommandRecordingLease(ERhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept
{
	AssertOwner();
	return m_commandRecordingContext.Acquire(queueType, m_rhi.GetCurrentFrameIndex(), owner);
}

RhiCommandRecordingLease D3D12RenderDeviceServices::TakeCurrentGraphicsCommandRecordingLease() noexcept
{
	AssertOwner();
	return m_commandRecordingContext.TakeCurrentGraphicsCommandRecordingLease(m_rhi.GetCurrentFrameIndex());
}

RhiSubmissionToken D3D12RenderDeviceServices::SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	AssertOwner();
	return m_commandRecordingContext.SubmitBatch(leases, waitTokens);
}

void D3D12RenderDeviceServices::QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	AssertOwner();
	m_rhi.QueueWait(waitQueue, executionToken);
}

bool D3D12RenderDeviceServices::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	AssertOwner();
	return m_rhi.IsSubmissionComplete(token);
}

RhiSubmissionToken D3D12RenderDeviceServices::GetLastSubmittedToken(ERhiQueueType queueType) const noexcept
{
	AssertOwner();
	return m_rhi.GetLastSubmittedToken(queueType);
}

void D3D12RenderDeviceServices::SubmitNativeFrame(std::uint64_t frameId) noexcept
{
	WaitForAsyncQueues();
	(void) SubmitCurrentGraphicsCommandList({});
	m_rhi.NotifyFrameLatencyMarker(ERhiFrameLatencyMarker::RenderSubmitEnd, frameId);
	PresentFrame(frameId);
}

void D3D12RenderDeviceServices::WaitForAsyncQueues() noexcept
{
	for (const ERhiQueueType queueType : {ERhiQueueType::Compute, ERhiQueueType::Copy})
	{
		m_rhi.QueueWait(ERhiQueueType::Graphics, m_rhi.GetLastSubmittedToken(queueType));
	}
}

void D3D12RenderDeviceServices::PresentFrame(std::uint64_t frameId) noexcept
{
	m_rhi.NotifyFrameLatencyMarker(ERhiFrameLatencyMarker::PresentStart, frameId);
	m_swapChain.Present();
	m_rhi.NotifyFrameLatencyMarker(ERhiFrameLatencyMarker::PresentEnd, frameId);
}

void D3D12RenderDeviceServices::AdvanceFrameInFlight() noexcept
{
	AssertOwner();
	m_swapChain.UpdateCurrentBackBufferIndex();
	m_currentFrameIndex = (m_currentFrameIndex + 1u) % m_swapChain.GetMaximumFramesInFlight();
}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
void D3D12RenderDeviceServices::BindExternalCapture(RhiExternalCapture& capture) noexcept
{
	// Bind the native device and the window owned by its presentation swapchain.
	capture.Bind(m_rhi.GetDevice().Get(), GetWin32WindowHandle(m_swapChain.GetHostWindow()));
}
#endif
