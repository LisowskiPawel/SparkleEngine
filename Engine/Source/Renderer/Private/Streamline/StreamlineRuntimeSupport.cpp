// The process-wide Streamline runtime: its lifetime and the frame events it must be told about.

#include "PCH.h"
#include "Streamline/StreamlineRuntimeSupport.h"

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "Streamline/StreamlineFeatureSupport.h"

#include <Windows.h>
#include <vulkan/vulkan.h>

#include <sl_helpers.h>
#include <sl_helpers_vk.h>
#include <sl_pcl.h>
#include <sl_reflex.h>

#include <condition_variable>
#include <mutex>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineRuntimeLogger, "Renderer.Streamline.Runtime");

class StreamlineRuntime final
{
public:
	static bool Initialize(RhiBackendApi backendApi)
	{
		if (backendApi != RhiBackendApi::D3D12 && backendApi != RhiBackendApi::Vulkan)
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

		const sl::Preferences preferences = BuildPreferences(backendApi);
		const bool bInitialized = slInit(preferences, sl::kSDKVersion) == sl::Result::eOk;
		if (bInitialized && backendApi == RhiBackendApi::Vulkan)
		{
			AppendVulkanExtensions(sl::kFeatureDLSS);
			AppendVulkanExtensions(sl::kFeatureDLSS_RR);
		}
		{
			std::lock_guard lock(s_mutex);
			s_backendApi = backendApi;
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
			.RuntimeShutdown = &ShutdownFromInterposer,
			.VulkanExtensionRequirements = &GetVulkanExtensionRequirements
		};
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
		if (bInitialized && slShutdown() != sl::Result::eOk)
		{
			SPDLOG_LOGGER_WARN(g_streamlineRuntimeLogger, "Streamline shutdown reported a failure.");
		}
		{
			std::lock_guard lock(s_mutex);
			s_stage = RuntimeStage::Inactive;
			s_vulkanInstanceExtensions.clear();
			s_vulkanDeviceExtensions.clear();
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

		return QueryFeature(feature, capabilities.Adapter);
	}

	static void SetApplicationFrameMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept { SetFrameMarker(marker, frameId, nullptr); }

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

	// Streamline owns the returned names until slShutdown.
	static void AppendVulkanExtensions(sl::Feature feature)
	{
		sl::FeatureRequirements requirements{};
		if (slGetFeatureRequirements(feature, requirements) != sl::Result::eOk)
		{
			return;
		}
		s_vulkanInstanceExtensions.insert(s_vulkanInstanceExtensions.end(), requirements.vkInstanceExtensions, requirements.vkInstanceExtensions + requirements.vkNumInstanceExtensions);
		s_vulkanDeviceExtensions.insert(s_vulkanDeviceExtensions.end(), requirements.vkDeviceExtensions, requirements.vkDeviceExtensions + requirements.vkNumDeviceExtensions);
	}

	static RhiVulkanExtensionRequirements GetVulkanExtensionRequirements(void*) noexcept { return {.Instance = s_vulkanInstanceExtensions, .Device = s_vulkanDeviceExtensions}; }

	static sl::Result BindNativeDevice(NativeGraphicsDeviceHandle nativeDevice) noexcept
	{
		if (s_backendApi != RhiBackendApi::Vulkan)
		{
			return slSetD3DDevice(nativeDevice.Value);
		}

		const auto& vulkan = *static_cast<const RhiVulkanNativeDevice*>(nativeDevice.Value);
		sl::VulkanInfo info{};
		info.device = static_cast<VkDevice>(vulkan.Device);
		info.instance = static_cast<VkInstance>(vulkan.Instance);
		info.physicalDevice = static_cast<VkPhysicalDevice>(vulkan.PhysicalDevice);
		info.computeQueueFamily = vulkan.ComputeQueueFamily;
		info.graphicsQueueFamily = vulkan.GraphicsQueueFamily;
		return slSetVulkanInfo(info);
	}

	static bool SetNativeDevice(NativeGraphicsDeviceHandle nativeDevice, const RhiAdapterIdentity& adapter, void*) noexcept
	{
		CallLease call(RuntimeStage::Initialized);
		if (!call || !nativeDevice)
		{
			return false;
		}

		const bool bDeviceBound = BindNativeDevice(nativeDevice) == sl::Result::eOk;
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

	static bool UpgradeInterface(RhiInterposerInterfaceKind kind, void** nativeInterface, void*) noexcept
	{
		CallLease call(RuntimeStage::DeviceBound);
		if (!call || nativeInterface == nullptr)
		{
			return false;
		}
		if (kind != RhiInterposerInterfaceKind::QueuePresentFunction)
		{
			return slUpgradeInterface(nativeInterface) == sl::Result::eOk;
		}

		// Streamline runs its per-frame bookkeeping in the present proxy that the interposer module exports.
		const HMODULE interposer = GetModuleHandleW(L"sl.interposer.dll");
		const FARPROC present = interposer != nullptr ? GetProcAddress(interposer, "vkQueuePresentKHR") : nullptr;
		if (present == nullptr)
		{
			return false;
		}
		*nativeInterface = reinterpret_cast<void*>(present);
		return true;
	}

	static bool ResolveNativeInterface(RhiInterposerInterfaceKind, void* externalInterface, void** nativeInterface, void*) noexcept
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

	static sl::PCLMarker ToPclMarker(RhiFrameLatencyMarker marker) noexcept
	{
		switch (marker)
		{
			case RhiFrameLatencyMarker::SimulationStart:
				return sl::PCLMarker::eSimulationStart;
			case RhiFrameLatencyMarker::SimulationEnd:
				return sl::PCLMarker::eSimulationEnd;
			case RhiFrameLatencyMarker::RenderSubmitStart:
				return sl::PCLMarker::eRenderSubmitStart;
			case RhiFrameLatencyMarker::RenderSubmitEnd:
				return sl::PCLMarker::eRenderSubmitEnd;
			case RhiFrameLatencyMarker::PresentStart:
				return sl::PCLMarker::ePresentStart;
			case RhiFrameLatencyMarker::PresentEnd:
				return sl::PCLMarker::ePresentEnd;
		}
		Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Unknown external frame marker.");
	}

	static void SetFrameMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId, void*) noexcept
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
		if (marker == RhiFrameLatencyMarker::SimulationStart && s_bReflexSupported && slReflexSleep(*frameToken) != sl::Result::eOk)
		{
			Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline Reflex sleep failed for the active frame.");
		}
		if (slPCLSetMarker(ToPclMarker(marker), *frameToken) != sl::Result::eOk)
		{
			Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline PCL rejected a frame marker.");
		}
	}

	static void ShutdownFromInterposer(void*) noexcept { Shutdown(); }

	static sl::Preferences BuildPreferences(RhiBackendApi backendApi)
	{
		// Reflex and PCL on Vulkan depend on Streamline's swap-chain proxies, so that backend loads the image features only.
		static constexpr sl::Feature features[] = {sl::kFeatureDLSS, sl::kFeatureDLSS_RR, sl::kFeaturePCL, sl::kFeatureReflex};
		const bool bVulkan = backendApi == RhiBackendApi::Vulkan;
		sl::Preferences preferences{};
		preferences.featuresToLoad = features;
		preferences.numFeaturesToLoad = bVulkan ? 2u : static_cast<std::uint32_t>(std::size(features));

		preferences.flags = sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eUseManualHooking | sl::PreferenceFlags::eUseFrameBasedResourceTagging;

		preferences.engine = sl::EngineType::eCustom;
		preferences.engineVersion = "SparkleEngine-Development";
		preferences.projectId = "535041524B4C45454E47494E45303031";
		preferences.renderAPI = bVulkan ? sl::RenderAPI::eVulkan : sl::RenderAPI::eD3D12;
		return preferences;
	}

	static bool HasAdapterLuid(const RhiAdapterIdentity& adapter) noexcept { return adapter.NativeLuidSizeInBytes > 0u && adapter.NativeLuidSizeInBytes <= adapter.NativeLuid.size(); }

	static bool ValidateBackend(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop) noexcept
	{
		const bool bBoundBackend = capabilities.BackendApi == s_backendApi && nativeInterop;
		return bBoundBackend && HasAdapterLuid(capabilities.Adapter);
	}

	inline static std::mutex s_mutex;
	inline static std::condition_variable s_idle;
	inline static RuntimeStage s_stage = RuntimeStage::Inactive;
	inline static RhiBackendApi s_backendApi = RhiBackendApi::Unknown;
	inline static std::vector<const char*> s_vulkanInstanceExtensions;
	inline static std::vector<const char*> s_vulkanDeviceExtensions;
	inline static bool s_bPclSupported = false;
	inline static bool s_bReflexSupported = false;
	inline static bool s_bInitializing = false;
	inline static bool s_bShuttingDown = false;
	inline static std::uint32_t s_activeCalls = 0;
};

RhiInterposerHooks InitializeSharedStreamlineRuntime(RhiBackendApi backendApi)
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

void SetSharedStreamlineFrameMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept
{
	StreamlineRuntime::SetApplicationFrameMarker(marker, frameId);
}

bool IsStreamlineFeatureSupported(sl::Feature feature, const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop) noexcept
{
	return StreamlineRuntime::IsFeatureSupported(feature, capabilities, nativeInterop);
}
