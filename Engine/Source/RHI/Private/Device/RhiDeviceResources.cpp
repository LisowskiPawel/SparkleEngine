// Selects the backend for one window's device resources and owns their frame, recording and presentation sequence.
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Device/RhiCVars.h"
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif
#include "Device/RenderDeviceBackendFactory.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Platform/Public/Window/Win32WindowInterop.h"

#include <cassert>
#include <format>
#include <string>
#include <string_view>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rhiDeviceResourcesLogger, "RHI.Services");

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

static RhiPresentationConfiguration ResolvePresentationConfiguration() noexcept
{
	const RhiPresentationConfiguration configuration{.BackBufferCount = CVarBackBufferCount.Get(), .MaximumFramesInFlight = CVarMaximumFramesInFlight.Get()};
	if (configuration.BackBufferCount < RhiPresentationDefaults::MinBackBufferCount || configuration.BackBufferCount > RhiPresentationDefaults::MaxBackBufferCount)
	{
		const std::string failureMessage = std::format("r.BackBufferCount={} is outside the DXGI flip-model and Sparkle presentation range [2, 3].", configuration.BackBufferCount);

		FailCreation(failureMessage);
	}
	if (configuration.MaximumFramesInFlight < RhiPresentationDefaults::MinFramesInFlight || configuration.MaximumFramesInFlight > RhiPresentationDefaults::MaxFramesInFlight)
	{
		const std::string failureMessage = std::format("r.MaximumFramesInFlight={} is outside the supported range [1, 3].", configuration.MaximumFramesInFlight);
		FailCreation(failureMessage);
	}
	if (configuration.MaximumFramesInFlight > configuration.BackBufferCount)
	{
		const std::string failureMessage = std::format("r.MaximumFramesInFlight={} exceeds r.BackBufferCount={}.", configuration.MaximumFramesInFlight, configuration.BackBufferCount);
		FailCreation(failureMessage);
	}
	return configuration;
}

static std::unique_ptr<RhiDeviceResources> CreateBackendDeviceResources(Window& window, const RhiDeviceDesc& launch) noexcept
{
	const auto presentationConfiguration = ResolvePresentationConfiguration();
	const RhiBackendApi backendApi = launch.BackendApi;
	const RhiInterposerHooks interposerHooks = launch.InterposerHooks;
	switch (backendApi)
	{
		case RhiBackendApi::D3D12:
			return CreateD3D12DeviceResources(window, presentationConfiguration, interposerHooks);
		case RhiBackendApi::Vulkan:
			return CreateVulkanDeviceResources(window, presentationConfiguration, interposerHooks);
		case RhiBackendApi::Unknown:
		default:
			FailUnsupportedBackend(backendApi);
	}
}

static void LogCreatedDevice(RhiBackendApi backendApi, const RhiCapabilities& capabilities)
{
	const RhiAdapterIdentity& adapter = capabilities.Adapter;

	SPDLOG_LOGGER_INFO(
		g_rhiDeviceResourcesLogger,
		"Device created: backend={} adapter='{}' vendor={:#06x} device={:#06x}",
		RhiBackendApiToString(backendApi),
		adapter.Name,
		adapter.VendorId,
		adapter.DeviceId);
}

std::unique_ptr<RhiDeviceResources> RhiDeviceResources::Create(Window& window, const RhiDeviceDesc& launch) noexcept
{
	auto services = CreateBackendDeviceResources(window, launch);

	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	services->m_externalCapture = launch.ExternalCapture;
	if (launch.ExternalCapture)
	{
		// Bind the native device and the window owned by its presentation swapchain.
		void* const captureRoot = services->GetExternalCaptureRoot();
		void* const windowHandle = GetWin32WindowHandle(window);
		launch.ExternalCapture->Bind(captureRoot, windowHandle);
	}
	#endif
	const RhiCapabilities& capabilities = services->GetDynamicRhi().GetCapabilities();
	LogCreatedDevice(launch.BackendApi, capabilities);
	return services;
}

RhiCommandList& RhiDeviceResources::GetCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	GetDynamicRhi().GetResourceService().DrainCompletedResourceReleases();
	return m_currentGraphicsRecording.GetCommandList();
}

RhiCommandList& RhiDeviceResources::BeginCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	m_currentGraphicsRecording = AcquireCommandRecordingLease(RhiQueueType::Graphics, RhiCommandRecordingOwner::Coordinator);
	return m_currentGraphicsRecording.GetCommandList();
}

RhiCommandRecordingLease RhiDeviceResources::TakeCurrentGraphicsCommandRecordingLease() noexcept
{
	AssertOwner();
	return std::move(m_currentGraphicsRecording);
}

void RhiDeviceResources::DiscardCurrentGraphicsRecording() noexcept
{
	m_currentGraphicsRecording = {};
}

void RhiDeviceResources::SettleForShutdown() noexcept
{
	AssertOwner();
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->Shutdown();
	}
	#endif
	SettleNativeDevice();
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	// Settle the crash session while the native device is still alive.
	if (auto* session = GpuCrashSession::Current())
	{
		session->Finish();
	}
	#endif
}

void RhiDeviceResources::ResizeSwapChain() noexcept
{
	AssertOwner();
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->InvalidateTarget();
	}
	#endif
	ResizeNativeSwapChain();
}

bool RhiDeviceResources::BeginFrame(std::uint64_t frameId) noexcept
{
	AssertOwner();
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->BeginFrame();
	}
	#endif
	DiscardCurrentGraphicsRecording();
	if (!BeginNativeFrame(frameId))
	{
		DiscardCurrentGraphicsRecording();
		#if SPARKLE_WITH_EXTERNAL_CAPTURE
		if (m_externalCapture)
		{
			m_externalCapture->InvalidateTarget();
			m_externalCapture->EndFrame();
		}
		#endif
		return false;
	}

	return true;
}

void RhiDeviceResources::RetireFrameDescriptors(std::uint32_t frameIndex) noexcept
{
	GetDynamicRhi().GetDescriptorService().BeginFrame(frameIndex);
}

void RhiDeviceResources::SubmitFrame(std::uint64_t frameId) noexcept
{
	AssertOwner();
	SubmitNativeFrame(frameId);
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->EndFrame();
	}
	#endif
}
