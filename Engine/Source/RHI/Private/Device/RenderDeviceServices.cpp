#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif
#include "Device/RenderDeviceBackendFactory.h"

#include "Core/Public/Diagnostics/Logger.h"

#include <cassert>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderDeviceServicesLogger, "RHI.Services");

RenderDeviceServices::~RenderDeviceServices() noexcept
{
	AssertOwner();
	assert(!m_currentGraphicsRecording.IsValid());
}

void RenderDeviceServices::AssertOwner(std::source_location location) const noexcept
{
	m_owner.AssertAccess(location);
}

void RenderDeviceServices::BindExternalCapture(RhiExternalCapture&) noexcept
{
}

static void LogCreatedDevice(ERhiBackendApi backendApi, const RhiCapabilities& capabilities)
{
	const RhiAdapterIdentity& adapter = capabilities.Adapter;

	SPDLOG_LOGGER_INFO(
		g_renderDeviceServicesLogger,
		"Device created: backend={} adapter='{}' vendor={:#06x} device={:#06x}",
		RhiBackendApiToString(backendApi),
		adapter.Name,
		adapter.VendorId,
		adapter.DeviceId);
}

std::unique_ptr<RenderDeviceServices> RenderDeviceServices::Create(Window& window, const RhiDeviceLaunch& launch) noexcept
{
	auto services = CreateRenderDeviceBackend(window, launch);

	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	services->m_externalCapture = launch.ExternalCapture;
	if (launch.ExternalCapture)
	{
		services->BindExternalCapture(*launch.ExternalCapture);
	}
	#endif
	LogCreatedDevice(launch.BackendApi, services->GetCapabilities());
	return services;
}

const RhiCapabilities& RenderDeviceServices::GetCapabilities() const noexcept
{
	return GetRenderHardwareInterface().GetCapabilities();
}

RhiImGuiRenderer& RenderDeviceServices::GetImGuiRenderer() noexcept
{
	AssertOwner();
	return GetRenderHardwareInterface().GetImGuiRenderer();
}

RenderCommandList& RenderDeviceServices::GetCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	GetRenderHardwareInterface().GetResourceService().DrainCompletedResourceReleases();
	return m_currentGraphicsRecording.GetCommandList();
}

RenderCommandList& RenderDeviceServices::BeginCurrentGraphicsCommandList() noexcept
{
	AssertOwner();
	m_currentGraphicsRecording = AcquireCommandRecordingLease(ERhiQueueType::Graphics, RhiCommandRecordingOwner::Coordinator);
	return m_currentGraphicsRecording.GetCommandList();
}

RhiCommandRecordingLease RenderDeviceServices::TakeCurrentGraphicsCommandRecordingLease() noexcept
{
	AssertOwner();
	return std::move(m_currentGraphicsRecording);
}

void RenderDeviceServices::DiscardCurrentGraphicsRecording() noexcept
{
	m_currentGraphicsRecording = {};
}

void RenderDeviceServices::SettleForShutdown() noexcept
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

void RenderDeviceServices::ResizeSwapChain() noexcept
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

bool RenderDeviceServices::BeginFrame(std::uint64_t frameId) noexcept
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

void RenderDeviceServices::RetireFrameDescriptors(std::uint32_t frameIndex) noexcept
{
	GetRenderHardwareInterface().GetDescriptorService().BeginFrame(frameIndex);
}

void RenderDeviceServices::SubmitFrame(std::uint64_t frameId) noexcept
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
