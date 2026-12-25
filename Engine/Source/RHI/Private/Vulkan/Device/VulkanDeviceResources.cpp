#include "Device/RenderDeviceBackendFactory.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

#include "Vulkan/Commands/VulkanCommandRecordingContext.h"
#include "Vulkan/Commands/VulkanFrameSubmission.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Presentation/VulkanPresentationService.h"
#include "Vulkan/Presentation/VulkanSwapChain.h"
#include "Vulkan/Device/VulkanDynamicRhi.h"

class VulkanDeviceResources final : public RhiDeviceResources
{
public:
	VulkanDeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept;
	~VulkanDeviceResources() noexcept override;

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

	void BeginFrameRecording();
	bool AcquireFrameBackBuffer();

	VulkanDevice m_device;
	VulkanGpuMemoryAllocator m_memoryAllocator;
	VulkanSwapChain m_swapChain;
	VulkanDynamicRhi m_rhi;
	VulkanCommandRecordingContext m_commandRecordingContext;
	std::uint32_t m_currentFrameIndex = 0;
	VulkanFrameSubmission m_frameSubmission;
};

std::unique_ptr<RhiDeviceResources> CreateVulkanDeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept
{
	return std::make_unique<VulkanDeviceResources>(window, presentationConfiguration, interposerHooks);
}

VulkanDeviceResources::VulkanDeviceResources(Window& window, const RhiPresentationConfiguration& presentationConfiguration, RhiInterposerHooks interposerHooks) noexcept :
	m_device(interposerHooks),
	m_memoryAllocator(m_device),
	m_swapChain(m_device, window, presentationConfiguration),
	m_rhi(m_device, m_swapChain, m_memoryAllocator),
	m_commandRecordingContext(m_device, m_memoryAllocator, m_rhi.GetVulkanDescriptors(), m_swapChain.GetMaximumFramesInFlight()),
	m_frameSubmission(m_device, m_swapChain, m_commandRecordingContext, m_currentFrameIndex)
{
	m_device.NotifyInterposerPresentationReady(true);
}

VulkanDeviceResources::~VulkanDeviceResources() noexcept
{
	AssertOwner();
	DiscardCurrentGraphicsRecording();
	// Streamline shutdown requires the native swap chain and device to remain alive.
	m_device.ShutdownInterposer();
}

DynamicRhi& VulkanDeviceResources::GetDynamicRhi() noexcept
{
	AssertOwner();
	return m_rhi;
}

const DynamicRhi& VulkanDeviceResources::GetDynamicRhi() const noexcept
{
	AssertOwner();
	return m_rhi;
}

void VulkanDeviceResources::SettleNativeDevice() noexcept
{
	m_frameSubmission.ResetPresentation();
	m_rhi.WaitForIdle();
}

void VulkanDeviceResources::ResizeNativeSwapChain() noexcept
{
	m_frameSubmission.DrainForSwapChainRecreation();
	m_swapChain.Resize();
	m_rhi.RebuildSwapChainBackBufferViews();
}

bool VulkanDeviceResources::BeginNativeFrame(std::uint64_t frameId) noexcept
{
	m_memoryAllocator.SetCurrentFrameIndex(static_cast<std::uint32_t>(frameId));
	m_rhi.SetCurrentFrameIndex(m_currentFrameIndex);
	BeginFrameRecording();
	return AcquireFrameBackBuffer();
}

void VulkanDeviceResources::PrepareCommandRecording() noexcept
{
	AssertOwner();
	m_rhi.GetVulkanDescriptors().PublishRecordingReadView();
	m_memoryAllocator.PublishRecordingReadView();
}

void VulkanDeviceResources::BeginFrameRecording()
{
	m_frameSubmission.BeginFrame();

	m_commandRecordingContext.BeginFrame(m_currentFrameIndex);
	RetireFrameDescriptors(m_currentFrameIndex);
	(void) BeginCurrentGraphicsCommandList();
}

bool VulkanDeviceResources::AcquireFrameBackBuffer()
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

	auto& commandList = static_cast<VulkanCommandList&>(GetCurrentGraphicsCommandList());
	// Graph imports and direct presentation share a present-ready acquired image.
	m_rhi.GetVulkanPresentation().TransitionCurrentBackBuffer(commandList.GetVulkanCommandBuffer(), RhiResourceState::Present);
	return true;
}

RhiCommandRecordingLease VulkanDeviceResources::AcquireCommandRecordingLease(RhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept
{
	AssertOwner();
	return m_commandRecordingContext.Acquire(queueType, m_currentFrameIndex, owner);
}

RhiSubmissionToken VulkanDeviceResources::SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept
{
	AssertOwner();
	return m_frameSubmission.SubmitBatch(leases, waits);
}

void VulkanDeviceResources::QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	AssertOwner();
	m_frameSubmission.QueueWait(waitQueue, executionToken);
}

bool VulkanDeviceResources::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	AssertOwner();
	return m_frameSubmission.IsSubmissionComplete(token);
}

RhiSubmissionToken VulkanDeviceResources::GetLastSubmittedToken(RhiQueueType queueType) const noexcept
{
	AssertOwner();
	return m_frameSubmission.GetLastSubmittedToken(queueType);
}

void VulkanDeviceResources::SubmitNativeFrame(std::uint64_t) noexcept
{
	if (!m_frameSubmission.HasAcquiredBackBuffer())
	{
		return;
	}

	auto& commandList = static_cast<VulkanCommandList&>(GetCurrentGraphicsCommandList());
	m_rhi.GetVulkanPresentation().PrepareCurrentBackBufferForPresentation(commandList);
	if (m_frameSubmission.SubmitAndPresent(TakeCurrentGraphicsCommandRecordingLease()))
	{
		ResizeNativeSwapChain();
	}
}

void VulkanDeviceResources::AdvanceFrameInFlight() noexcept
{
	AssertOwner();
	m_currentFrameIndex = (m_currentFrameIndex + 1u) % m_swapChain.GetMaximumFramesInFlight();
	m_rhi.SetCurrentFrameIndex(m_currentFrameIndex);
}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
void* VulkanDeviceResources::GetExternalCaptureRoot() noexcept
{
	// Vulkan uses the dispatch-table root inside VkInstance, as specified by
	// RenderDoc's RENDERDOC_DEVICEPOINTER_FROM_VKINSTANCE, never VkDevice.
	return *reinterpret_cast<void**>(m_device.GetInstance());
}
#endif
