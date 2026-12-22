#include "../PCH.h"
#include "Streamline/StreamlineRuntimeSupport.h"

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Interop/RhiInteropService.h"
#include "Streamline/StreamlineFeatureSupport.h"

#include <sl_dlss.h>
#include <sl_dlss_d.h>
#include <sl_helpers.h>
#include <sl_pcl.h>
#include <sl_reflex.h>

#include <condition_variable>
#include <mutex>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineRuntimeLogger, "Renderer.Streamline.Runtime");

class StreamlineRuntime final
{
public:
	static bool Initialize(ERhiBackendApi backendApi)
	{
		if (backendApi != ERhiBackendApi::D3D12)
		{
			return false;
		}

		{
			std::lock_guard lock(s_mutex);
			if (s_stage != RuntimeStage::Inactive)
			{
				return true;
			}
			if (s_bInitializing || s_bShuttingDown)
			{
				return false;
			}
			s_bInitializing = true;
		}

		const sl::Preferences preferences = BuildPreferences();
		const bool bInitialized = slInit(preferences, sl::kSDKVersion) == sl::Result::eOk;
		{
			std::lock_guard lock(s_mutex);
			s_bInitializing = false;
			s_stage = bInitialized ? RuntimeStage::Initialized : RuntimeStage::Inactive;
		}
		s_idle.notify_all();
		return bInitialized;
	}

	static RhiInterposerHooks GetInterposerHooks() noexcept
	{
		std::lock_guard lock(s_mutex);
		if (s_stage == RuntimeStage::Inactive || s_bShuttingDown)
		{
			return {};
		}

		return RhiInterposerHooks{
		    .DeviceCreated = &SetNativeDevice,
		    .UpgradeInterface = &UpgradeInterface,
		    .ResolveNativeInterface = &ResolveNativeInterface,
		    .PresentationReady = &SetPresentationReady,
		    .FrameMarker = &SetFrameMarker,
		    .RuntimeShutdown = &ShutdownFromInterposer};
	}

	static void Shutdown() noexcept
	{
		bool bInitialized = false;
		{
			std::unique_lock lock(s_mutex);
			s_bShuttingDown = true;
			s_idle.wait(lock, [] { return s_activeCalls == 0 && !s_bInitializing; });
			bInitialized = s_stage != RuntimeStage::Inactive;
		}
		if (bInitialized)
		{
			(void) slShutdown();
		}
		{
			std::lock_guard lock(s_mutex);
			s_stage = RuntimeStage::Inactive;
			s_bPclSupported = false;
			s_bReflexSupported = false;
			s_bShuttingDown = false;
		}
	}

	static bool IsFeatureSupported(sl::Feature feature, const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop) noexcept
	{
		if (!ValidateBackend(capabilities, nativeInterop))
		{
			return false;
		}

		CallLease call(RuntimeStage::PresentationReady);
		if (!call)
		{
			return false;
		}

		return QueryFeature(feature, capabilities.ExternalFeatureInterop.Adapter);
	}

	static void SetApplicationFrameMarker(ERhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept { SetFrameMarker(marker, frameId, nullptr); }

private:
	enum class RuntimeStage : std::uint8_t
	{
		Inactive,
		Initialized,
		DeviceBound,
		PresentationReady,
	};

	class CallLease final
	{
	public:
		explicit CallLease(RuntimeStage requiredStage) noexcept
		{
			std::lock_guard lock(s_mutex);
			if (!s_bShuttingDown && s_stage >= requiredStage)
			{
				++s_activeCalls;
				m_bAcquired = true;
			}
		}

		~CallLease() noexcept
		{
			if (!m_bAcquired)
			{
				return;
			}
			{
				std::lock_guard lock(s_mutex);
				--s_activeCalls;
			}
			s_idle.notify_all();
		}

		explicit operator bool() const noexcept { return m_bAcquired; }

	private:
		bool m_bAcquired = false;
	};

	static bool QueryFeature(sl::Feature feature, const RhiAdapterIdentity& adapter) noexcept
	{
		auto luid = adapter.NativeLuid;
		sl::AdapterInfo info{};
		info.deviceLUID = luid.data();
		info.deviceLUIDSizeInBytes = adapter.NativeLuidSizeInBytes;
		return slIsFeatureSupported(feature, info) == sl::Result::eOk;
	}

	static bool SetNativeDevice(NativeGraphicsDeviceHandle nativeDevice, const RhiAdapterIdentity& adapter, void*) noexcept
	{
		CallLease call(RuntimeStage::Initialized);
		if (!call || !nativeDevice)
		{
			return false;
		}

		const bool bDeviceBound = slSetD3DDevice(nativeDevice.Value) == sl::Result::eOk;
		bool bPclSupported = false;
		bool bReflexSupported = false;
		if (bDeviceBound && HasAdapterLuid(adapter))
		{
			bPclSupported = QueryFeature(sl::kFeaturePCL, adapter);
			bReflexSupported = QueryFeature(sl::kFeatureReflex, adapter);
			if (bReflexSupported && slReflexSetOptions(sl::ReflexOptions{}) != sl::Result::eOk)
			{
				Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline Reflex rejected its initial latency configuration.");
			}
		}
		{
			std::lock_guard lock(s_mutex);
			s_stage = bDeviceBound ? RuntimeStage::DeviceBound : RuntimeStage::Initialized;
			s_bPclSupported = bPclSupported;
			s_bReflexSupported = bReflexSupported;
		}
		return bDeviceBound;
	}

	static bool UpgradeInterface(ERhiInterposerInterfaceKind, void** nativeInterface, void*) noexcept
	{
		CallLease call(RuntimeStage::DeviceBound);
		return call && nativeInterface != nullptr && slUpgradeInterface(nativeInterface) == sl::Result::eOk;
	}

	static bool ResolveNativeInterface(ERhiInterposerInterfaceKind, void* externalInterface, void** nativeInterface, void*) noexcept
	{
		CallLease call(RuntimeStage::Initialized);
		return call && externalInterface != nullptr && nativeInterface != nullptr && slGetNativeInterface(externalInterface, nativeInterface) == sl::Result::eOk;
	}

	static void SetPresentationReady(bool bReady, void*) noexcept
	{
		std::lock_guard lock(s_mutex);
		const bool bDeviceReady = s_stage >= RuntimeStage::DeviceBound;
		if (!s_bShuttingDown && bDeviceReady)
		{
			s_stage = bReady ? RuntimeStage::PresentationReady : RuntimeStage::DeviceBound;
		}
	}

	static sl::PCLMarker ToPclMarker(ERhiFrameLatencyMarker marker) noexcept
	{
		switch (marker)
		{
			case ERhiFrameLatencyMarker::SimulationStart:
				return sl::PCLMarker::eSimulationStart;
			case ERhiFrameLatencyMarker::SimulationEnd:
				return sl::PCLMarker::eSimulationEnd;
			case ERhiFrameLatencyMarker::RenderSubmitStart:
				return sl::PCLMarker::eRenderSubmitStart;
			case ERhiFrameLatencyMarker::RenderSubmitEnd:
				return sl::PCLMarker::eRenderSubmitEnd;
			case ERhiFrameLatencyMarker::PresentStart:
				return sl::PCLMarker::ePresentStart;
			case ERhiFrameLatencyMarker::PresentEnd:
				return sl::PCLMarker::ePresentEnd;
		}
		Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Unknown external frame marker.");
	}

	static void SetFrameMarker(ERhiFrameLatencyMarker marker, std::uint64_t frameId, void*) noexcept
	{
		CallLease call(RuntimeStage::PresentationReady);
		if (!call || !s_bPclSupported)
		{
			return;
		}

		const std::uint32_t frameIndex = static_cast<std::uint32_t>(frameId);
		sl::FrameToken* frameToken = nullptr;
		if (slGetNewFrameToken(frameToken, &frameIndex) != sl::Result::eOk || frameToken == nullptr)
		{
			Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline could not resolve the logical frame token.");
		}
		if (marker == ERhiFrameLatencyMarker::SimulationStart && s_bReflexSupported && slReflexSleep(*frameToken) != sl::Result::eOk)
		{
			Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline Reflex sleep failed for the active frame.");
		}
		if (slPCLSetMarker(ToPclMarker(marker), *frameToken) != sl::Result::eOk)
		{
			Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline PCL rejected a frame marker.");
		}
	}

	static void ShutdownFromInterposer(void*) noexcept { Shutdown(); }

	static sl::Preferences BuildPreferences()
	{
		static constexpr sl::Feature features[] = {sl::kFeatureDLSS, sl::kFeatureDLSS_RR, sl::kFeaturePCL, sl::kFeatureReflex};
		sl::Preferences preferences{};
		preferences.featuresToLoad = features;
		preferences.numFeaturesToLoad = static_cast<std::uint32_t>(std::size(features));

		preferences.flags = sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eUseManualHooking | sl::PreferenceFlags::eUseFrameBasedResourceTagging;

		preferences.engine = sl::EngineType::eCustom;
		preferences.engineVersion = "SparkleEngine-Development";
		preferences.projectId = "535041524B4C45454E47494E45303031";
		preferences.renderAPI = sl::RenderAPI::eD3D12;
		return preferences;
	}

	static bool HasAdapterLuid(const RhiAdapterIdentity& adapter) noexcept { return adapter.NativeLuidSizeInBytes > 0u && adapter.NativeLuidSizeInBytes <= adapter.NativeLuid.size(); }

	static bool ValidateBackend(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop) noexcept
	{
		const RhiExternalFeatureInteropCapabilities& interop = capabilities.ExternalFeatureInterop;

		const bool bCommonInteropGraphicsQueue = interop.bExposesNativeDevice && interop.bExposesNativeGraphicsQueue;
		const bool bCommonInteropCommandList = bCommonInteropGraphicsQueue && (interop.bExposesNativeGraphicsCommandList);
		const bool bCommonInteropNativeResources = bCommonInteropCommandList && (interop.bExposesNativeResources);
		const bool bCommonInterop = bCommonInteropNativeResources && (interop.bSupportsExternalProviderEvaluation);

		return capabilities.BackendApi == ERhiBackendApi::D3D12 && bCommonInterop && nativeInterop && HasAdapterLuid(interop.Adapter);
	}

	inline static std::mutex s_mutex;
	inline static std::condition_variable s_idle;
	inline static RuntimeStage s_stage = RuntimeStage::Inactive;
	inline static bool s_bPclSupported = false;
	inline static bool s_bReflexSupported = false;
	inline static bool s_bInitializing = false;
	inline static bool s_bShuttingDown = false;
	inline static std::uint32_t s_activeCalls = 0;
};

RhiInterposerHooks InitializeSharedStreamlineRuntime(ERhiBackendApi backendApi)
{
	if (!StreamlineRuntime::Initialize(backendApi))
	{
		return {};
	}
	return StreamlineRuntime::GetInterposerHooks();
}

void ShutdownSharedStreamlineRuntime() noexcept
{
	StreamlineRuntime::Shutdown();
}

void SetSharedStreamlineFrameMarker(ERhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept
{
	StreamlineRuntime::SetApplicationFrameMarker(marker, frameId);
}

bool IsStreamlineFeatureSupported(sl::Feature feature, const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop) noexcept
{
	return StreamlineRuntime::IsFeatureSupported(feature, capabilities, nativeInterop);
}
