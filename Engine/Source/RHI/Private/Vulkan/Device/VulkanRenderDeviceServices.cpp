#include "Platform/Public/Window/Win32WindowInterop.h"

#include "Device/RenderDeviceBackendFactory.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif

#include "Vulkan/Commands/VulkanCommandRecordingContext.h"
#include "Vulkan/Commands/VulkanFrameSubmission.h"
#include "Vulkan/Commands/VulkanRhiCommandList.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Presentation/VulkanBackBufferPresentation.h"
#include "Vulkan/Presentation/VulkanSwapChain.h"
#include "Vulkan/VulkanRenderHardwareInterface.h"

class VulkanRenderDeviceServices final : public RenderDeviceServices
{
public:
	VulkanRenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
	~VulkanRenderDeviceServices() noexcept override;

private:
	RenderHardwareInterface& GetRenderHardwareInterface() noexcept override;
	const RenderHardwareInterface& GetRenderHardwareInterface() const noexcept override;
	void SettleNativeDevice() noexcept override;
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	void BindExternalCapture(RhiExternalCapture& capture) noexcept override;
	#endif
	void ResizeNativeSwapChain() noexcept override;
	bool BeginNativeFrame(std::uint64_t frameId) noexcept override;
	void PrepareCommandRecording() noexcept override;
	RhiCommandRecordingLease AcquireCommandRecordingLease(ERhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept override;
	RhiSubmissionToken SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept override;
	void QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept override;
	bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept override;
	RhiSubmissionToken GetLastSubmittedToken(ERhiQueueType queueType) const noexcept override;
	void SubmitNativeFrame(std::uint64_t frameId) noexcept override;
	void AdvanceFrameInFlight() noexcept override;

	void BeginFrameRecording();
	bool AcquireFrameBackBuffer();

	VulkanRhi m_rhi;
	VulkanGpuMemoryAllocator m_memoryAllocator;
	VulkanSwapChain m_swapChain;
	VulkanRenderHardwareInterface m_renderHardwareInterface;
	VulkanCommandRecordingContext m_commandRecordingContext;
	std::uint32_t m_currentFrameIndex = 0;
	VulkanFrameSubmission m_frameSubmission;
};

std::unique_ptr<RenderDeviceServices> CreateVulkanRenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept
{
	return std::make_unique<VulkanRenderDeviceServices>(window, presentationConfiguration, interposerHooks);
}

VulkanRenderDeviceServices::VulkanRenderDeviceServices(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept :
	m_rhi(interposerHooks),
	m_memoryAllocator(m_rhi),
	m_swapChain(m_rhi, window, presentationConfiguration),
	m_renderHardwareInterface(m_rhi, m_swapChain, m_memoryAllocator),
	m_commandRecordingContext(m_rhi, m_memoryAllocator, m_renderHardwareInterface.GetVulkanDescriptors(), m_swapChain.GetMaximumFramesInFlight()),
	m_frameSubmission(m_rhi, m_swapChain, m_commandRecordingContext, m_currentFrameIndex)
{
	m_rhi.NotifyInterposerPresentationReady(true);
}

VulkanRenderDeviceServices::~VulkanRenderDeviceServices() noexcept
{
	AssertOwner();
	DiscardCurrentGraphicsRecording();
	// Streamline shutdown requires the native swap chain and device to remain alive.
	m_rhi.ShutdownInterposer();
}

RenderHardwareInterface& VulkanRenderDeviceServices::GetRenderHardwareInterface() noexcept
{
	AssertOwner();
	return m_renderHardwareInterface;
}

const RenderHardwareInterface& VulkanRenderDeviceServices::GetRenderHardwareInterface() const noexcept
{
	AssertOwner();
	return m_renderHardwareInterface;
}

void VulkanRenderDeviceServices::SettleNativeDevice() noexcept
{
	m_frameSubmission.ResetPresentation();
	m_renderHardwareInterface.WaitForIdle();
}

void VulkanRenderDeviceServices::ResizeNativeSwapChain() noexcept
{
	m_frameSubmission.DrainForSwapChainRecreation();
	m_swapChain.Resize();
	m_renderHardwareInterface.RebuildSwapChainBackBufferViews();
}

bool VulkanRenderDeviceServices::BeginNativeFrame(std::uint64_t frameId) noexcept
{
	m_memoryAllocator.SetCurrentFrameIndex(static_cast<std::uint32_t>(frameId));
	m_renderHardwareInterface.SetCurrentFrameIndex(m_currentFrameIndex);
	BeginFrameRecording();
	return AcquireFrameBackBuffer();
}

void VulkanRenderDeviceServices::PrepareCommandRecording() noexcept
{
	AssertOwner();
	m_renderHardwareInterface.GetVulkanDescriptors().PublishRecordingReadView();
	m_memoryAllocator.PublishRecordingReadView();
}

void VulkanRenderDeviceServices::BeginFrameRecording()
{
	m_frameSubmission.BeginFrame();

	m_commandRecordingContext.BeginFrame(m_currentFrameIndex);
	RetireFrameDescriptors(m_currentFrameIndex);
	(void) BeginCurrentGraphicsCommandList();
}

bool VulkanRenderDeviceServices::AcquireFrameBackBuffer()
{
	bool bAcquired = m_frameSubmission.AcquireBackBuffer();
	if (!bAcquired && m_swapChain.ConsumeResizeRequest())
	{
		ResizeNativeSwapChain();
		bAcquired = m_frameSubmission.AcquireBackBuffer();
	}
	if (!bAcquired)
	{
		return false;
	}

	auto& commandList = static_cast<VulkanRhiCommandList&>(GetCurrentGraphicsCommandList());
	// Graph imports and direct presentation share a present-ready acquired image.
	m_renderHardwareInterface.GetVulkanPresentation().TransitionCurrentBackBuffer(commandList.GetVulkanCommandBuffer(), ResourceState::Present);
	return true;
}

RhiCommandRecordingLease VulkanRenderDeviceServices::AcquireCommandRecordingLease(ERhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept
{
	AssertOwner();
	return m_commandRecordingContext.Acquire(queueType, m_currentFrameIndex, owner);
}

RhiSubmissionToken VulkanRenderDeviceServices::SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept
{
	AssertOwner();
	return m_frameSubmission.SubmitBatch(leases, waits);
}

void VulkanRenderDeviceServices::QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	AssertOwner();
	m_frameSubmission.QueueWait(waitQueue, executionToken);
}

bool VulkanRenderDeviceServices::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	AssertOwner();
	return m_frameSubmission.IsSubmissionComplete(token);
}

RhiSubmissionToken VulkanRenderDeviceServices::GetLastSubmittedToken(ERhiQueueType queueType) const noexcept
{
	AssertOwner();
	return m_frameSubmission.GetLastSubmittedToken(queueType);
}

void VulkanRenderDeviceServices::SubmitNativeFrame(std::uint64_t) noexcept
{
	if (!m_frameSubmission.HasAcquiredBackBuffer())
	{
		return;
	}

	auto& commandList = static_cast<VulkanRhiCommandList&>(GetCurrentGraphicsCommandList());
	m_renderHardwareInterface.GetVulkanPresentation().PrepareCurrentBackBufferForPresentation(commandList);
	if (m_frameSubmission.SubmitAndPresent(TakeCurrentGraphicsCommandRecordingLease()))
	{
		ResizeNativeSwapChain();
	}
}

void VulkanRenderDeviceServices::AdvanceFrameInFlight() noexcept
{
	AssertOwner();
	m_currentFrameIndex = (m_currentFrameIndex + 1u) % m_swapChain.GetMaximumFramesInFlight();
	m_renderHardwareInterface.SetCurrentFrameIndex(m_currentFrameIndex);
}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
void VulkanRenderDeviceServices::BindExternalCapture(RhiExternalCapture& capture) noexcept
{
	// Vulkan uses the dispatch-table root inside VkInstance, as specified by
	// RenderDoc's RENDERDOC_DEVICEPOINTER_FROM_VKINSTANCE, never VkDevice.
	capture.Bind(*reinterpret_cast<void**>(m_rhi.GetInstance()), GetWin32WindowHandle(m_swapChain.GetHostWindow()));
}
#endif
