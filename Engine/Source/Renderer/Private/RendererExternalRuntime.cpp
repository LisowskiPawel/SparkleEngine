// Owns the process-wide graphics integrations that must be running before the device is created and stay alive after it is gone.

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#include "RendererExternalRuntime.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Assets/Public/Cooked/CookedAssetPaths.h"
  #include "RHI/Public/Diagnostics/RhiGpuCrash.h"
  #include "RHI/Public/Shaders/GlobalShaderMapFormat.h"
#endif

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Integrations/NVIDIA/Streamline/StreamlineRuntime.h"
#include "Core/Public/Diagnostics/Error.h"

RendererExternalRuntime::RendererExternalRuntime(const RendererGraphicsLaunch& graphicsLaunch)
{
	m_deviceDesc.BackendApi = graphicsLaunch.BackendApi;

	if (graphicsLaunch.bGpuCrashDebugging)
	{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #if SPARKLE_WITH_EXTERNAL_CAPTURE
		const bool bCaptureRequested = graphicsLaunch.CaptureProvider != ExternalCaptureProvider::None;
		if (bCaptureRequested)
		{
			throw Diagnostics::Error("Aftermath and active frame capture require separate launches.");
		}
  #endif

		const std::filesystem::path shaderRoot = Filesystem::GetCookedShaderRootPath();
		const RhiGpuCrashPaths crashPaths{
			.UserStateRoot = Filesystem::GetUserStateRootPath(),
			.CookedShaderRoot = shaderRoot,
			.CookedShaderSymbolsRoot = Filesystem::GetCookedShaderSymbolsRootPath(),
			.GlobalShaderMap = shaderRoot / kGlobalShaderMapFileName,
			.CookedShaderLibrary = shaderRoot / kCookedShaderLibraryFileName};
		m_gpuCrash = std::make_unique<RhiGpuCrash>(graphicsLaunch.BackendApi, crashPaths);
#else
		throw Diagnostics::Error("GPU crash debugging requires the diagnostic product variant.");
#endif
	}

#if SPARKLE_WITH_EXTERNAL_CAPTURE
	const bool bIsCaptureRequested = graphicsLaunch.CaptureProvider != ExternalCaptureProvider::None;
	if (bIsCaptureRequested)
	{
		const std::filesystem::path& userStateRoot = Filesystem::GetUserStateRootPath();
		m_externalCapture = std::make_unique<RhiExternalCapture>(graphicsLaunch.BackendApi, graphicsLaunch.CaptureProvider, userStateRoot);
		m_deviceDesc.ExternalCapture = m_externalCapture.get();
	}
#endif

	m_deviceDesc.InterposerHooks = InitializeStreamlineRuntime(m_deviceDesc.BackendApi);
}

RendererExternalRuntime::~RendererExternalRuntime() noexcept
{
	m_owner.AssertAccess();
	ShutdownStreamlineRuntime();

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrash.reset();
#endif
}

const RhiDeviceDesc& RendererExternalRuntime::GetDeviceDesc() const noexcept
{
	m_owner.AssertAccess();
	return m_deviceDesc;
}

void RendererExternalRuntime::BeginSimulationFrame(std::uint64_t frameId) noexcept
{
	m_owner.AssertAccess();
	SetStreamlineFrameMarker(RhiFrameLatencyMarker::SimulationStart, frameId);
}

void RendererExternalRuntime::EndSimulationFrame(std::uint64_t frameId) noexcept
{
	m_owner.AssertAccess();
	SetStreamlineFrameMarker(RhiFrameLatencyMarker::SimulationEnd, frameId);
}
