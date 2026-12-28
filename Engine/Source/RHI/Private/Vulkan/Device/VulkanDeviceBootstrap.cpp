// Creates the Vulkan instance, picks the adapter that serves the engine best and creates its device.

#include "Vulkan/Device/VulkanDevice.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Device/RhiDeviceSettings.h"
#include "Vulkan/Device/VulkanDeviceCreation.h"
#include "Vulkan/Device/VulkanDeviceExtensions.h"
#include "Vulkan/Diagnostics/VulkanResult.h"

#include <algorithm>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

static void RequireLoaderVersion() noexcept
{
	std::uint32_t loaderApiVersion = 0;
	const VkResult result = vkEnumerateInstanceVersion(&loaderApiVersion);
	VulkanResult::RequireSuccess(result, "vkEnumerateInstanceVersion", g_vulkanRhiLogger);

	const bool bLoaderApiVersionBelowLimit = loaderApiVersion < VK_API_VERSION_1_3;
	if (bLoaderApiVersionBelowLimit)
	{
		Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, "Vulkan 1.3 is required by the engine's SPIR-V 1.6 runtime shader contract.");
	}
}

static std::vector<const char*> SelectInstanceExtensions(std::span<const VkExtensionProperties> available, std::span<const char* const> interposerExtensions)
{
	std::vector<const char*> extensions{VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
	for (const char* const name : interposerExtensions)
	{
		const bool bContains = VulkanDeviceExtensions::Contains(available, name);
		if (bContains)
		{
			extensions.push_back(name);
		}
	}

	return extensions;
}

static std::vector<const char*> SelectInstanceLayers()
{
#if ENGINE_GPU_VALIDATION
	std::uint32_t count = 0;
	VkResult result = vkEnumerateInstanceLayerProperties(&count, nullptr);
	VulkanResult::RequireSuccess(result, "vkEnumerateInstanceLayerProperties", g_vulkanRhiLogger);
	std::vector<VkLayerProperties> layers(count);
	result = vkEnumerateInstanceLayerProperties(&count, layers.data());
	VulkanResult::RequireSuccess(result, "vkEnumerateInstanceLayerProperties", g_vulkanRhiLogger);

	constexpr const char* validationLayer = "VK_LAYER_KHRONOS_validation";

	const auto isValidationLayer = [](const VkLayerProperties& layer)
	{
		const bool bMatches = std::string_view(layer.layerName) == validationLayer;
		return bMatches;
	};

	const bool bHasMatch = std::ranges::any_of(layers, isValidationLayer);
	if (bHasMatch)
	{
		std::vector<const char*> instanceLayers = {validationLayer};
		return instanceLayers;
	}

	SPDLOG_LOGGER_WARN(g_vulkanRhiLogger, "Vulkan validation requested, but {} is unavailable.", validationLayer);
#endif

	return {};
}

void VulkanDevice::CreateInstance() noexcept
{
	RequireLoaderVersion();
	const std::vector<VkExtensionProperties> available = VulkanDeviceExtensions::ReadInstance();
	const RhiVulkanExtensionRequirements interposerRequirements = GetInterposerExtensionRequirements();
	const std::vector<const char*> layers = SelectInstanceLayers();
	std::vector<const char*> extensions = SelectInstanceExtensions(available, interposerRequirements.Instance);

#if ENGINE_GPU_VALIDATION
	m_bDebugUtilsEnabled = VulkanDeviceExtensions::Contains(available, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	if (m_bDebugUtilsEnabled)
	{
		extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	}
	else
	{
		SPDLOG_LOGGER_WARN(g_vulkanRhiLogger, "Vulkan debug utils extension is unavailable.");
	}
#endif

	const VkApplicationInfo applicationInfo{
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pApplicationName = "Sparkle",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = "SparkleEngine",
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = VK_API_VERSION_1_3};

	const VkInstanceCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pApplicationInfo = &applicationInfo,
		.enabledLayerCount = static_cast<std::uint32_t>(layers.size()),
		.ppEnabledLayerNames = layers.data(),
		.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size()),
		.ppEnabledExtensionNames = extensions.data()};
	const VkResult result = vkCreateInstance(&createInfo, nullptr, &m_instance);
	VulkanResult::RequireSuccess(result, "vkCreateInstance", g_vulkanRhiLogger);
}

struct PhysicalDeviceCandidate final
{
	VkPhysicalDevice Device = VK_NULL_HANDLE;
	VkPhysicalDeviceProperties Properties = {};
	VkPhysicalDeviceFeatures2 Features = {};
	VkPhysicalDeviceVulkan12Features Features12 = {};
	VkPhysicalDeviceVulkan13Features Features13 = {};
	VulkanQueueTopology QueueTopology;
	std::uint32_t Score = 0;
};

static std::uint32_t ScorePhysicalDevice(const VkPhysicalDeviceProperties& properties) noexcept
{
	const bool bCVarPreferHighPerformanceAdapter = static_cast<bool>(CVarPreferHighPerformanceAdapter.Get());
	if (bCVarPreferHighPerformanceAdapter)
	{
		const bool bDiscreteGpu = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
		if (bDiscreteGpu)
		{
			return 300;
		}

		const bool bIntegratedGpu = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
		if (bIntegratedGpu)
		{
			return 200;
		}
	}
	else
	{
		const bool bIsIntegratedGpu = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
		if (bIsIntegratedGpu)
		{
			return 300;
		}
	}

	const auto scorePhysicalDevice = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 10u : 100u;
	return scorePhysicalDevice;
}

static std::vector<VkPhysicalDevice> EnumeratePhysicalDevices(VkInstance instance)
{
	std::uint32_t deviceCount = 0;
	VkResult result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
	const bool bNoDevices = !VulkanResult::Succeeded(result) || deviceCount == 0;
	if (bNoDevices)
	{
		Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, "No Vulkan physical devices were found.");
	}

	std::vector<VkPhysicalDevice> devices(deviceCount);
	auto* const devicesData = devices.data();
	result = vkEnumeratePhysicalDevices(instance, &deviceCount, devicesData);
	VulkanResult::RequireSuccess(result, "vkEnumeratePhysicalDevices", g_vulkanRhiLogger);

	return devices;
}

static bool InspectPhysicalDevice(VkPhysicalDevice device, PhysicalDeviceCandidate& candidate)
{
	candidate.Device = device;
	candidate.Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	candidate.Features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
	candidate.Features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
	vkGetPhysicalDeviceProperties(device, &candidate.Properties);

	const bool bApiVersionBelowLimit = candidate.Properties.apiVersion < VK_API_VERSION_1_3;
	if (bApiVersionBelowLimit)
	{
		return false;
	}

	candidate.Features.pNext = &candidate.Features12;
	candidate.Features12.pNext = &candidate.Features13;
	vkGetPhysicalDeviceFeatures2(device, &candidate.Features);

	const bool bMissingStorageImageAccess = candidate.Features.features.shaderStorageImageReadWithoutFormat != VK_TRUE || candidate.Features.features.shaderStorageImageWriteWithoutFormat != VK_TRUE;
	const bool bMissingFeatures = bMissingStorageImageAccess || candidate.Features12.scalarBlockLayout != VK_TRUE;
	if (bMissingFeatures)
	{
		return false;
	}

	const bool bSupportsQueueSynchronization = candidate.Features12.timelineSemaphore == VK_TRUE && candidate.Features13.synchronization2 == VK_TRUE;
	if (!bSupportsQueueSynchronization)
	{
		return false;
	}

	candidate.Features.pNext = nullptr;
	candidate.Features12.pNext = nullptr;

	candidate.QueueTopology = VulkanQueueTopology::Select(device);
	const bool bSupportsRendering = candidate.QueueTopology.Supports(RhiQueueType::Graphics) && candidate.QueueTopology.Supports(RhiQueueType::Compute);
	const bool bUnsupportedDevice = !bSupportsRendering || !candidate.QueueTopology.Supports(RhiQueueType::Copy);
	if (bUnsupportedDevice)
	{
		return false;
	}

	candidate.Score = ScorePhysicalDevice(candidate.Properties);
	return true;
}

static std::vector<PhysicalDeviceCandidate> CollectEligibleDevices(std::span<const VkPhysicalDevice> devices)
{
	std::vector<PhysicalDeviceCandidate> candidates;
	for (VkPhysicalDevice device : devices)
	{
		PhysicalDeviceCandidate candidate;
		const bool bInspectPhysicalDevice = InspectPhysicalDevice(device, candidate);
		if (bInspectPhysicalDevice)
		{
			candidates.push_back(std::move(candidate));
		}
	}

	return candidates;
}

static void ApplySupportedFeatures(const PhysicalDeviceCandidate& selected, VulkanFeatureStatus& status) noexcept
{
	status.bSupportsDynamicRendering = selected.Features13.dynamicRendering == VK_TRUE;
	status.bEnabledSamplerAnisotropy = selected.Features.features.samplerAnisotropy == VK_TRUE;
	status.bSupportsFillModeNonSolid = selected.Features.features.fillModeNonSolid == VK_TRUE;
	status.bSupportsDualSourceBlending = selected.Features.features.dualSrcBlend == VK_TRUE;
	status.bSupportsShaderInt64 = selected.Features.features.shaderInt64 == VK_TRUE;
	status.bEnabledShaderFloat64 = selected.Features.features.shaderFloat64 == VK_TRUE;
	status.bEnabledHostQueryReset = selected.Features12.hostQueryReset == VK_TRUE;
	status.bNonUniformSampledImagesEnabled = selected.Features12.shaderSampledImageArrayNonUniformIndexing == VK_TRUE;
	status.bEnabledPartiallyBoundDescriptorArrays = selected.Features12.descriptorBindingPartiallyBound == VK_TRUE;
	status.bSupportsShaderDemoteToHelperInvocation = selected.Features13.shaderDemoteToHelperInvocation == VK_TRUE;
	status.bSupportsDescriptorIndexing = selected.Features12.descriptorIndexing == VK_TRUE;
}

void VulkanDevice::SelectPhysicalDevice() noexcept
{
	const std::vector<VkPhysicalDevice> devices = EnumeratePhysicalDevices(m_instance);
	std::vector<PhysicalDeviceCandidate> candidates = CollectEligibleDevices(devices);
	const bool bCandidatesEmpty = candidates.empty();
	if (bCandidatesEmpty)
	{
		Diagnostics::Fatal(
			g_vulkanRhiLogger,
			__FILE__,
			__LINE__,
			"No Vulkan 1.3 physical device exposes the required queues, timeline semaphores, synchronization2, scalar block layout, and formatless storage images.");
	}

	PhysicalDeviceCandidate& selected = *std::ranges::max_element(candidates, {}, &PhysicalDeviceCandidate::Score);
	m_physicalDevice = selected.Device;
	m_queueTopology = std::move(selected.QueueTopology);
	ApplySupportedFeatures(selected, m_featureStatus);
}

void VulkanDevice::CreateLogicalDevice() noexcept
{
	const RhiVulkanExtensionRequirements interposerRequirements = GetInterposerExtensionRequirements();
	m_device = CreateVulkanLogicalDevice(m_physicalDevice, m_queueTopology, interposerRequirements.Device, m_featureStatus);
	CreateCommandQueues();
}
