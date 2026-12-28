// Owns the process-wide lifetime of NVIDIA's frame-interposing SDK and the frame events it must be told about.

#include "PCH.h"
#include "Integrations/NVIDIA/Streamline/StreamlineRuntime.h"

#include "Integrations/NVIDIA/Streamline/StreamlineFeatureSupport.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"

#include <Windows.h>
#include <vulkan/vulkan.h>

#include <sl_helpers.h>
#include <sl_helpers_vk.h>
#include <sl_pcl.h>
#include <sl_reflex.h>

#include <algorithm>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineRuntimeLogger, "Renderer.Streamline.Runtime");

enum class StreamlineRuntimeStage : std::uint8_t
{
	Inactive,
	Initialized,
	DeviceBound,
	PresentationReady,
};

struct StreamlineRuntimeState final
{
	StreamlineRuntimeStage Stage = StreamlineRuntimeStage::Inactive;
	RhiBackendApi BackendApi = RhiBackendApi::Unknown;
	std::vector<const char*> VulkanInstanceExtensions;
	std::vector<const char*> VulkanDeviceExtensions;
	// What the SDK can run on the device; empty until the device is bound.
	std::vector<sl::Feature> SupportedFeatures;
};

// The game thread marks frames while the render thread may be shutting the SDK down. Whoever calls into the SDK holds
// the lock shared, and whoever changes the runtime's stage holds it alone.
static std::shared_mutex s_mutex;
static StreamlineRuntimeState s_runtime;

// Reflex and PCL on Vulkan depend on Streamline's swap-chain proxies, so that backend loads the image features only.
static std::span<const sl::Feature> GetFeaturesToLoad(RhiBackendApi backendApi) noexcept
{
	static constexpr sl::Feature features[] = {sl::kFeatureDLSS, sl::kFeatureDLSS_RR, sl::kFeaturePCL, sl::kFeatureReflex};
	return backendApi == RhiBackendApi::Vulkan ? std::span(features).first(2) : std::span(features);
}

static std::vector<sl::Feature> QuerySupportedFeatures(const RhiAdapterIdentity& adapter)
{
	if (adapter.NativeLuidSizeInBytes == 0u)
	{
		return {};
	}

	RhiAdapterIdentity identity = adapter;
	sl::AdapterInfo info{};
	info.deviceLUID = identity.NativeLuid.data();
	info.deviceLUIDSizeInBytes = identity.NativeLuidSizeInBytes;

	std::vector<sl::Feature> supported;
	for (const sl::Feature feature : GetFeaturesToLoad(s_runtime.BackendApi))
	{
		const sl::Result result = slIsFeatureSupported(feature, info);
		if (result == sl::Result::eOk)
		{
			supported.push_back(feature);
		}
		else
		{
			SPDLOG_LOGGER_WARN(g_streamlineRuntimeLogger, "{} is not available on this device. SDK result {}.", sl::getFeatureAsStr(feature), static_cast<int>(result));
		}
	}
	return supported;
}

static bool IsSupported(sl::Feature feature) noexcept
{
	return std::ranges::find(s_runtime.SupportedFeatures, feature) != s_runtime.SupportedFeatures.end();
}

// Streamline owns the returned names until slShutdown.
static void AppendVulkanExtensions(sl::Feature feature)
{
	sl::FeatureRequirements requirements{};
	if (slGetFeatureRequirements(feature, requirements) != sl::Result::eOk)
	{
		return;
	}
	s_runtime.VulkanInstanceExtensions.insert(s_runtime.VulkanInstanceExtensions.end(), requirements.vkInstanceExtensions, requirements.vkInstanceExtensions + requirements.vkNumInstanceExtensions);
	s_runtime.VulkanDeviceExtensions.insert(s_runtime.VulkanDeviceExtensions.end(), requirements.vkDeviceExtensions, requirements.vkDeviceExtensions + requirements.vkNumDeviceExtensions);
}

static RhiVulkanExtensionRequirements GetVulkanExtensionRequirements(void*) noexcept
{
	return {.Instance = s_runtime.VulkanInstanceExtensions, .Device = s_runtime.VulkanDeviceExtensions};
}

static sl::Result BindNativeDevice(NativeGraphicsDeviceHandle nativeDevice) noexcept
{
	if (s_runtime.BackendApi != RhiBackendApi::Vulkan)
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
	std::unique_lock lock(s_mutex);
	if (s_runtime.Stage == StreamlineRuntimeStage::Inactive || !nativeDevice)
	{
		return false;
	}

	if (BindNativeDevice(nativeDevice) != sl::Result::eOk)
	{
		return false;
	}
	s_runtime.Stage = StreamlineRuntimeStage::DeviceBound;
	s_runtime.SupportedFeatures = QuerySupportedFeatures(adapter);
	if (IsSupported(sl::kFeatureReflex) && slReflexSetOptions(sl::ReflexOptions{}) != sl::Result::eOk)
	{
		Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline Reflex rejected its initial latency configuration.");
	}
	return true;
}

static bool UpgradeInterface(RhiInterposerInterfaceKind kind, void** nativeInterface, void*) noexcept
{
	std::shared_lock lock(s_mutex);
	if (s_runtime.Stage < StreamlineRuntimeStage::DeviceBound || nativeInterface == nullptr)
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
	std::shared_lock lock(s_mutex);
	const bool bResolvable = s_runtime.Stage != StreamlineRuntimeStage::Inactive && externalInterface != nullptr;
	return bResolvable && nativeInterface != nullptr && slGetNativeInterface(externalInterface, nativeInterface) == sl::Result::eOk;
}

static void SetPresentationReady(bool bReady, void*) noexcept
{
	std::unique_lock lock(s_mutex);
	if (s_runtime.Stage >= StreamlineRuntimeStage::DeviceBound)
	{
		s_runtime.Stage = bReady ? StreamlineRuntimeStage::PresentationReady : StreamlineRuntimeStage::DeviceBound;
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
	std::shared_lock lock(s_mutex);
	if (s_runtime.Stage != StreamlineRuntimeStage::PresentationReady || !IsSupported(sl::kFeaturePCL))
	{
		return;
	}

	const std::uint32_t frameIndex = static_cast<std::uint32_t>(frameId);
	sl::FrameToken* frameToken = nullptr;
	if (slGetNewFrameToken(frameToken, &frameIndex) != sl::Result::eOk || frameToken == nullptr)
	{
		Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline could not resolve the logical frame token.");
	}
	if (marker == RhiFrameLatencyMarker::SimulationStart && IsSupported(sl::kFeatureReflex) && slReflexSleep(*frameToken) != sl::Result::eOk)
	{
		Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline Reflex sleep failed for the active frame.");
	}
	if (slPCLSetMarker(ToPclMarker(marker), *frameToken) != sl::Result::eOk)
	{
		Diagnostics::Fatal(g_streamlineRuntimeLogger, __FILE__, __LINE__, "Streamline PCL rejected a frame marker.");
	}
}

static sl::Preferences BuildPreferences(RhiBackendApi backendApi)
{
	const std::span<const sl::Feature> features = GetFeaturesToLoad(backendApi);
	sl::Preferences preferences{};
	preferences.featuresToLoad = features.data();
	preferences.numFeaturesToLoad = static_cast<std::uint32_t>(features.size());
	preferences.flags = sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eUseManualHooking | sl::PreferenceFlags::eUseFrameBasedResourceTagging;

	preferences.engine = sl::EngineType::eCustom;
	preferences.engineVersion = "SparkleEngine-Development";
	preferences.projectId = "535041524B4C45454E47494E45303031";
	preferences.renderAPI = backendApi == RhiBackendApi::Vulkan ? sl::RenderAPI::eVulkan : sl::RenderAPI::eD3D12;
	return preferences;
}

void ShutdownStreamlineRuntime() noexcept
{
	std::unique_lock lock(s_mutex);
	if (s_runtime.Stage != StreamlineRuntimeStage::Inactive && slShutdown() != sl::Result::eOk)
	{
		SPDLOG_LOGGER_WARN(g_streamlineRuntimeLogger, "Streamline shutdown reported a failure.");
	}
	s_runtime = {};
}

RhiInterposerHooks InitializeStreamlineRuntime(RhiBackendApi backendApi)
{
	std::unique_lock lock(s_mutex);
	const sl::Preferences preferences = BuildPreferences(backendApi);
	if (slInit(preferences, sl::kSDKVersion) != sl::Result::eOk)
	{
		return {};
	}

	s_runtime.Stage = StreamlineRuntimeStage::Initialized;
	s_runtime.BackendApi = backendApi;
	if (backendApi == RhiBackendApi::Vulkan)
	{
		AppendVulkanExtensions(sl::kFeatureDLSS);
		AppendVulkanExtensions(sl::kFeatureDLSS_RR);
	}
	return RhiInterposerHooks{
		.DeviceCreated = &SetNativeDevice,
		.UpgradeInterface = &UpgradeInterface,
		.ResolveNativeInterface = &ResolveNativeInterface,
		.PresentationReady = &SetPresentationReady,
		.FrameMarker = &SetFrameMarker,
		.RuntimeShutdown = [](void*) noexcept { ShutdownStreamlineRuntime(); },
		.VulkanExtensionRequirements = &GetVulkanExtensionRequirements};
}

bool IsStreamlineFeatureSupported(sl::Feature feature) noexcept
{
	std::shared_lock lock(s_mutex);
	return IsSupported(feature);
}

void SetStreamlineFrameMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept
{
	SetFrameMarker(marker, frameId, nullptr);
}
