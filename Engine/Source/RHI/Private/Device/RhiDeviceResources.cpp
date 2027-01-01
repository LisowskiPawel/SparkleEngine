// Owns the frame of one window on every backend: its recording, submission, presentation and the retirement of what it used.

#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Readback/RhiTextureReadback.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"

#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif
#include "Commands/CommandQueue.h"
#include "Commands/CommandRecordingContext.h"
#include "Device/GraphicsDevice.h"
#include "Device/RhiBackendFactories.h"
#include "Memory/GpuMemoryAllocator.h"
#include "Presentation/RhiPresentationSettings.h"
#include "Presentation/SwapChain.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Platform/Public/Window/Win32WindowInterop.h"

#include <cassert>
#include <string>
#include <string_view>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rhiDeviceResourcesLogger, "RHI.Device");

RhiDeviceResources::RhiDeviceResources(const RhiDeviceDesc& desc) noexcept :
	m_interposerHooks(desc.InterposerHooks)
{
}

RhiDeviceResources::~RhiDeviceResources() noexcept
{
	AssertOwner();
	assert(!m_currentGraphicsRecording.IsValid());
}

void RhiDeviceResources::AssertOwner(std::source_location location) const noexcept
{
	m_owner.AssertAccess(location);
}

void* RhiDeviceResources::GetExternalCaptureRoot() noexcept
{
	return nullptr;
}

[[noreturn]] static void FailCreation(std::string_view message) noexcept
{
	Diagnostics::Fatal(g_rhiDeviceResourcesLogger, __FILE__, __LINE__, message);
}

[[noreturn]] static void FailUnsupportedBackend(RhiBackendApi api) noexcept
{
	FailCreation(std::string("RHI backend '") + RhiBackendApiToString(api) + "' is not available in this RhiDeviceResources build.");
}

static std::unique_ptr<RhiDeviceResources> CreateBackendDeviceResources(Window& window, const RhiDeviceDesc& launch) noexcept
{
	RequireUsablePresentationSettings(launch);
	const RhiBackendApi backendApi = launch.BackendApi;
	switch (backendApi)
	{
		case RhiBackendApi::D3D12:
		{
			auto backendDeviceResources = CreateD3D12DeviceResources(window, launch);
			return backendDeviceResources;
		}

		case RhiBackendApi::Vulkan:
		{
			auto backendDeviceResources = CreateVulkanDeviceResources(window, launch);
			return backendDeviceResources;
		}

		case RhiBackendApi::Unknown:
		default:
			FailUnsupportedBackend(backendApi);
	}
}

static void LogCreatedDevice(RhiBackendApi backendApi, const RhiCapabilities& capabilities)
{
	const RhiAdapterIdentity& adapter = capabilities.Adapter;

	const auto backendName = RhiBackendApiToString(backendApi);
	SPDLOG_LOGGER_INFO(g_rhiDeviceResourcesLogger, "Device created: backend={} adapter='{}' vendor={:#06x} device={:#06x}", backendName, adapter.Name, adapter.VendorId, adapter.DeviceId);
}

std::unique_ptr<RhiDeviceResources> RhiDeviceResources::Create(Window& window, const RhiDeviceDesc& launch) noexcept
{
	auto deviceResources = CreateBackendDeviceResources(window, launch);

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	deviceResources->m_externalCapture = launch.ExternalCapture;
	const bool bHasExternalCapture = static_cast<bool>(launch.ExternalCapture);
	if (bHasExternalCapture)
	{
		// Bind the native device and the window owned by its presentation swapchain.
		void* const captureRoot = deviceResources->GetExternalCaptureRoot();
		void* const windowHandle = GetWin32WindowHandle(window);
		launch.ExternalCapture->Bind(captureRoot, windowHandle);
	}
#endif

	const RhiCapabilities& capabilities = deviceResources->GetDynamicRhi().GetCapabilities();
	LogCreatedDevice(launch.BackendApi, capabilities);
	return deviceResources;
}

RhiCommandList& RhiDeviceResources::GetCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	GetDynamicRhi().GetResourceAllocator().DrainCompletedResourceReleases();
	auto& currentGraphicsCommandList = m_currentGraphicsRecording.GetCommandList();
	return currentGraphicsCommandList;
}

RhiCommandList& RhiDeviceResources::BeginCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	m_currentGraphicsRecording = AcquireCommandRecordingLease(RhiQueueType::Graphics, RhiCommandRecordingOwner::Coordinator);
	auto& beginCurrentGraphicsCommandList = m_currentGraphicsRecording.GetCommandList();
	return beginCurrentGraphicsCommandList;
}

RhiCommandRecordingLease RhiDeviceResources::AcquireCommandRecordingLease(RhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept
{
	AssertOwner();
	auto acquireCommandRecordingLease = GetCommandRecordingContext().Acquire(queueType, m_currentFrameIndex, owner);
	return acquireCommandRecordingLease;
}

RhiSubmissionToken RhiDeviceResources::SubmitCurrentGraphicsCommandList() noexcept
{
	RhiCommandRecordingLease recording = std::move(m_currentGraphicsRecording);
	const auto submitCurrentGraphicsCommandList = recording.IsValid() ? SubmitCommandRecordingBatch(std::span(&recording, 1)) : RhiSubmissionToken{};
	return submitCurrentGraphicsCommandList;
}

RhiSubmissionToken RhiDeviceResources::SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept
{
	AssertOwner();
	CommandRecordingContext& recordingContext = GetCommandRecordingContext();
	const bool bCanSubmit = recordingContext.CanSubmit(leases);
	if (!bCanSubmit)
	{
		return {};
	}

	const RhiQueueType queueType = leases.front().GetQueueType();
	const RhiSubmissionState queueWaits = TakeQueueWaits(queueType, waits);
	auto submitCommandRecordingBatch = recordingContext.Submit(leases, queueWaits);
	return submitCommandRecordingBatch;
}

RhiSubmissionState RhiDeviceResources::TakeQueueWaits(RhiQueueType queueType, const RhiSubmissionState& waits) noexcept
{
	RhiSubmissionState queueWaits = std::exchange(m_pendingQueueWaits[RhiQueueTypeToIndex(queueType)], {});
	for (std::size_t producerIndex = 0; producerIndex < RhiQueueTypeCount; ++producerIndex)
	{
		const RhiSubmissionToken producerToken = waits.GetToken(static_cast<RhiQueueType>(producerIndex));
		queueWaits.MarkUsed(producerToken);
	}

	return queueWaits;
}

void RhiDeviceResources::QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	AssertOwner();
	const bool bValidQueues = IsRhiQueueTypeValid(waitQueue) && executionToken.IsValid();
	const bool bCrossQueueWait = bValidQueues && waitQueue != executionToken.Queue;
	if (bCrossQueueWait)
	{
		m_pendingQueueWaits[RhiQueueTypeToIndex(waitQueue)].MarkUsed(executionToken);
	}
}

bool RhiDeviceResources::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	AssertOwner();
	const bool bSubmissionComplete = !token.IsValid() || GetDevice().GetCommandQueues()[RhiQueueTypeToIndex(token.Queue)]->IsSubmissionComplete(token.Value);
	return bSubmissionComplete;
}

RhiSubmissionToken RhiDeviceResources::GetLastSubmittedToken(RhiQueueType queueType) const noexcept
{
	AssertOwner();
	const auto lastSubmittedToken = IsRhiQueueTypeValid(queueType) ? GetDevice().GetCommandQueues()[RhiQueueTypeToIndex(queueType)]->GetLastSubmittedToken() : RhiSubmissionToken{};
	return lastSubmittedToken;
}

void RhiDeviceResources::SubmitFrameCommandList() noexcept
{
	for (const RhiQueueType queueType : {RhiQueueType::Compute, RhiQueueType::Copy})
	{
		const RhiSubmissionToken lastSubmission = GetLastSubmittedToken(queueType);
		QueueWait(RhiQueueType::Graphics, lastSubmission);
	}

	SubmitCurrentGraphicsCommandList();
}

void RhiDeviceResources::NotifyFrameLatencyMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept
{
	const bool bHasFrameMarker = m_interposerHooks.FrameMarker != nullptr;
	if (bHasFrameMarker)
	{
		m_interposerHooks.FrameMarker(marker, frameId, m_interposerHooks.UserData);
	}
}

std::uint32_t RhiDeviceResources::GetCurrentFrameIndex() const noexcept
{
	AssertOwner();
	return m_currentFrameIndex;
}

void RhiDeviceResources::AdvanceFrameInFlight() noexcept
{
	AssertOwner();
	m_currentFrameIndex = (m_currentFrameIndex + 1u) % GetDynamicRhi().GetCapabilities().MaximumFramesInFlight;
}

void RhiDeviceResources::DiscardCurrentGraphicsRecording() noexcept
{
	m_currentGraphicsRecording = {};
}

std::unique_ptr<RhiTextureReadback> RhiDeviceResources::BeginTextureReadback(const RhiTextureReadbackRequest& request) noexcept
{
	const std::uint32_t rowPitchAlignment = GetDynamicRhi().GetCapabilities().TextureRowPitchAlignment;
	return RhiTextureReadback::Begin(*this, GetMemoryAllocator(), rowPitchAlignment, request);
}

void RhiDeviceResources::WaitForIdle() noexcept
{
	AssertOwner();

	for (CommandQueue* const queue : GetDevice().GetCommandQueues())
	{
		queue->WaitForIdle();
	}
}

void RhiDeviceResources::SettleForShutdown() noexcept
{
	AssertOwner();

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const bool bHasExternalCapture = static_cast<bool>(m_externalCapture);
	if (bHasExternalCapture)
	{
		m_externalCapture->Shutdown();
	}
#endif

	WaitForIdle();
	GetMemoryAllocator().FlushPendingReleases();

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	// Settle the crash session while the native device is still alive.
	{
		auto* session = GpuCrashSession::Current();
		const bool bHasSession = static_cast<bool>(session);
		if (bHasSession)
		{
			session->Finish();
		}
	}
#endif
}

void RhiDeviceResources::ResizeSwapChain() noexcept
{
	AssertOwner();

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const bool bHasExternalCapture = static_cast<bool>(m_externalCapture);
	if (bHasExternalCapture)
	{
		m_externalCapture->InvalidateTarget();
	}
#endif

	GetSwapChain().Resize();
}

bool RhiDeviceResources::BeginFrame(std::uint64_t frameId) noexcept
{
	AssertOwner();

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const bool bHasExternalCapture = static_cast<bool>(m_externalCapture);
	if (bHasExternalCapture)
	{
		m_externalCapture->BeginFrame();
	}
#endif

	DiscardCurrentGraphicsRecording();
	BeginFrameRecording(frameId);

	auto& currentGraphicsCommandList = GetCurrentGraphicsCommandList();
	const bool bGetSwapChain = static_cast<bool>(GetSwapChain().AcquireBackBuffer(currentGraphicsCommandList, m_currentFrameIndex));
	if (!bGetSwapChain)
	{
		DiscardCurrentGraphicsRecording();

#if SPARKLE_WITH_EXTERNAL_CAPTURE
		const bool bExternalCapturePresent = static_cast<bool>(m_externalCapture);
		if (bExternalCapturePresent)
		{
			m_externalCapture->InvalidateTarget();
			m_externalCapture->EndFrame();
		}
#endif

		return false;
	}

	return true;
}

void RhiDeviceResources::BeginFrameRecording(std::uint64_t frameId) noexcept
{
	GetSwapChain().WaitForPresentationSlot();
	NotifyFrameLatencyMarker(RhiFrameLatencyMarker::RenderSubmitStart, frameId);
	GetMemoryAllocator().SetCurrentFrameIndex(static_cast<std::uint32_t>(frameId));

	// Waits until the GPU has finished the last frame that used this slot, so everything below can reuse its memory.
	GetCommandRecordingContext().BeginFrame(m_currentFrameIndex);
	GetDynamicRhi().GetDescriptorAllocator().BeginFrame(m_currentFrameIndex);
	GetMemoryAllocator().DrainCompletedReleases();
	BeginCurrentGraphicsCommandList();
}

void RhiDeviceResources::PrepareCommandRecording() noexcept
{
	AssertOwner();
	GetDynamicRhi().GetDescriptorAllocator().RefreshRecordingSnapshot();
	GetMemoryAllocator().RefreshRecordingSnapshot();
}

void RhiDeviceResources::SubmitFrame(std::uint64_t frameId) noexcept
{
	AssertOwner();
	SwapChain& swapChain = GetSwapChain();
	swapChain.PreparePresent();
	SubmitFrameCommandList();
	NotifyFrameLatencyMarker(RhiFrameLatencyMarker::RenderSubmitEnd, frameId);
	NotifyFrameLatencyMarker(RhiFrameLatencyMarker::PresentStart, frameId);
	swapChain.Present();
	NotifyFrameLatencyMarker(RhiFrameLatencyMarker::PresentEnd, frameId);

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const bool bHasExternalCapture = static_cast<bool>(m_externalCapture);
	if (bHasExternalCapture)
	{
		m_externalCapture->EndFrame();
	}
#endif
}
