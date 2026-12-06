#include "PCH.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"

#include "Device/RenderDeviceServices.h"
#include "Device/RhiDeviceLaunch.h"
#include "Core/RhiBackendSelection.h"
#include "Core/RhiCapabilities.h"
#include "Diagnostics/RhiExternalCapture.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif
#include "Device/RenderDeviceBackendFactory.h"
#include "Device/RenderDeviceBackendServices.h"

#include "Window/Window.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderDeviceServicesLogger, "RHI.Services");

struct RenderDeviceServices::State final
{
	Threading::OwnerThread Owner{"RenderDeviceServices"};
	std::unique_ptr<RenderDeviceBackendServices> Backend;
};

RenderDeviceServices::RenderDeviceServices() noexcept :
    m_state(std::make_unique<State>())
{
}

RenderDeviceServices::~RenderDeviceServices() noexcept
{
	m_state->Owner.AssertAccess();
}

RenderDeviceBackendServices& RenderDeviceServices::GetBackendServices(std::source_location location) noexcept
{
	m_state->Owner.AssertAccess(location);
	return *m_state->Backend;
}

const RenderDeviceBackendServices& RenderDeviceServices::GetBackendServices(std::source_location location) const noexcept
{
	m_state->Owner.AssertAccess(location);
	return *m_state->Backend;
}

static void LogCreatedDevice(ERhiBackendApi backendApi, const RhiCapabilities& capabilities)
{
	const RhiAdapterIdentity& adapter = capabilities.ExternalFeatureInterop.Adapter;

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
	auto services = std::unique_ptr<RenderDeviceServices>(new RenderDeviceServices());
	services->m_state->Backend = CreateRenderDeviceBackend(window, launch);

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	services->m_externalCapture = launch.ExternalCapture;
	if (launch.ExternalCapture)
	{
		services->GetBackendServices().BindExternalCapture(*launch.ExternalCapture);
	}
#endif
	LogCreatedDevice(launch.BackendApi, services->GetCapabilities());
	return services;
}

const RhiCapabilities& RenderDeviceServices::GetCapabilities() const noexcept
{
	const RenderDeviceBackendServices& backendServices = GetBackendServices();
	return backendServices.GetRenderHardwareInterface().GetCapabilities();
}

RenderHardwareInterface& RenderDeviceServices::GetRenderHardwareInterface() noexcept
{
	return GetBackendServices().GetRenderHardwareInterface();
}

const RenderHardwareInterface& RenderDeviceServices::GetRenderHardwareInterface() const noexcept
{
	const RenderDeviceBackendServices& backendServices = GetBackendServices();
	return backendServices.GetRenderHardwareInterface();
}

RhiImGuiRenderer& RenderDeviceServices::GetImGuiRenderer() noexcept
{
	return GetBackendServices().GetImGuiRenderer();
}

void RenderDeviceServices::SettleForShutdown() noexcept
{
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->Shutdown();
	}
#endif
	GetBackendServices().SettleForShutdown();
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	// Settle diagnostics before cache joins can wait behind their writer on I/O.
	if (auto* session = GpuCrashSession::Current())
	{
		session->Shutdown();
	}
#endif
}

void RenderDeviceServices::ResizeSwapChain() noexcept
{
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->InvalidateTarget();
	}
#endif
	GetBackendServices().ResizeSwapChain();
}

bool RenderDeviceServices::BeginFrame(std::uint64_t frameId) noexcept
{
	RenderDeviceBackendServices& backendServices = GetBackendServices();
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->BeginFrame(frameId);
	}
#endif
	if (!backendServices.BeginFrame(frameId))
	{
#if SPARKLE_WITH_EXTERNAL_CAPTURE
		if (m_externalCapture)
		{
			m_externalCapture->InvalidateTarget();
			m_externalCapture->EndFrame();
		}
#endif
		return false;
	}

	RenderHardwareInterface& renderHardwareInterface = backendServices.GetRenderHardwareInterface();
	renderHardwareInterface.GetDescriptorService().BeginFrame(renderHardwareInterface.GetCurrentFrameIndex());
	return true;
}

void RenderDeviceServices::PrepareCommandRecording() noexcept
{
	GetBackendServices().PrepareCommandRecording();
}

RenderCommandList& RenderDeviceServices::GetCurrentGraphicsCommandList() noexcept
{
	return GetBackendServices().GetCurrentGraphicsCommandList();
}

RenderCommandList& RenderDeviceServices::GetGraphicsCommandList(std::uint32_t frameIndex) noexcept
{
	return GetBackendServices().GetGraphicsCommandList(frameIndex);
}

RenderCommandList& RenderDeviceServices::BeginCurrentGraphicsCommandList() noexcept
{
	return GetBackendServices().BeginCurrentGraphicsCommandList();
}

RhiCommandRecordingLease RenderDeviceServices::AcquireCommandRecordingLease(ERhiQueueType queueType, RhiCommandRecordingOwner owner) noexcept
{
	return GetBackendServices().AcquireCommandRecordingLease(queueType, owner);
}

RhiCommandRecordingLease RenderDeviceServices::TakeCurrentGraphicsCommandRecordingLease() noexcept
{
	return GetBackendServices().TakeCurrentGraphicsCommandRecordingLease();
}

RhiSubmissionToken RenderDeviceServices::SubmitCommandRecordingLease(RhiCommandRecordingLease&& lease, std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	return GetBackendServices().SubmitCommandRecordingLease(std::move(lease), waitTokens);
}

RhiSubmissionToken RenderDeviceServices::SubmitCommandRecordingBatch(std::span<RhiCommandRecordingLease> leases, std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	return GetBackendServices().SubmitCommandRecordingBatch(leases, waitTokens);
}

RhiSubmissionToken RenderDeviceServices::SubmitCurrentGraphicsCommandList(std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	return GetBackendServices().SubmitCurrentGraphicsCommandList(waitTokens);
}

void RenderDeviceServices::QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	GetBackendServices().QueueWait(waitQueue, executionToken);
}

bool RenderDeviceServices::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	return GetBackendServices().IsSubmissionComplete(token);
}

RhiSubmissionToken RenderDeviceServices::GetLastSubmittedToken(ERhiQueueType queueType) const noexcept
{
	return GetBackendServices().GetLastSubmittedToken(queueType);
}

void RenderDeviceServices::SubmitFrame(std::uint64_t frameId) noexcept
{
	GetBackendServices().SubmitFrame(frameId);
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (m_externalCapture)
	{
		m_externalCapture->EndFrame();
	}
#endif
}

void RenderDeviceServices::AdvanceFrameInFlight() noexcept
{
	GetBackendServices().AdvanceFrameInFlight();
}
