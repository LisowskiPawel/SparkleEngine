// Owns the process-wide graphics integrations that must be running before the device is created and stay alive after it is gone.

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#include "RendererExternalRuntime.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "RHI/Public/Diagnostics/RhiGpuCrash.h"
#endif

#include "Streamline/StreamlineRuntimeSupport.h"
#include "Core/Public/Diagnostics/Error.h"

RendererExternalRuntime::RendererExternalRuntime(const RendererGraphicsLaunch& graphicsLaunch)
{
	m_deviceLaunch.BackendApi = graphicsLaunch.BackendApi;

	if (graphicsLaunch.bGpuCrashDebugging)
	{
		#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		#if SPARKLE_WITH_EXTERNAL_CAPTURE
		if (graphicsLaunch.CaptureProvider != ExternalCaptureProvider::None)
		{
			throw Diagnostics::Error("Aftermath and active frame capture require separate launches.");
		}
		#endif
		m_gpuCrash = std::make_unique<RhiGpuCrash>(graphicsLaunch.BackendApi);
		#else
		throw Diagnostics::Error("GPU crash debugging requires the diagnostic product variant.");
		#endif
	}

	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	if (graphicsLaunch.CaptureProvider != ExternalCaptureProvider::None)
	{
		m_externalCapture = std::make_unique<RhiExternalCapture>(graphicsLaunch.BackendApi, graphicsLaunch.CaptureProvider);
		m_deviceLaunch.ExternalCapture = m_externalCapture.get();
	}
	#endif

	m_deviceLaunch.InterposerHooks = InitializeSharedStreamlineRuntime(m_deviceLaunch.BackendApi);
}

RendererExternalRuntime::~RendererExternalRuntime() noexcept
{
	m_owner.AssertAccess();
	ShutdownSharedStreamlineRuntime();
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrash.reset();
	#endif
}

const RhiDeviceDesc& RendererExternalRuntime::GetDeviceDesc() const noexcept
{
	m_owner.AssertAccess();
	return m_deviceLaunch;
}

void RendererExternalRuntime::BeginSimulationFrame(std::uint64_t frameId) noexcept
{
	m_owner.AssertAccess();
	SetSharedStreamlineFrameMarker(RhiFrameLatencyMarker::SimulationStart, frameId);
}

void RendererExternalRuntime::EndSimulationFrame(std::uint64_t frameId) noexcept
{
	m_owner.AssertAccess();
	SetSharedStreamlineFrameMarker(RhiFrameLatencyMarker::SimulationEnd, frameId);
}
