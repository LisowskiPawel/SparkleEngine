#include "Vulkan/Device/VulkanDevice.h"

#include "Vulkan/Device/VulkanDeviceCreation.h"

#include "RHI/Public/Device/RhiCVars.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <utility>
#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

void VulkanDevice::CreateInstance() noexcept
{
	std::uint32_t loaderApiVersion = VK_API_VERSION_1_0;
	if (vkEnumerateInstanceVersion != nullptr)
	{
		(void) vkEnumerateInstanceVersion(&loaderApiVersion);
	}
	if (loaderApiVersion < VK_API_VERSION_1_3)
	{
		Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, "Vulkan 1.3 is required by the engine's SPIR-V 1.6 runtime shader contract.");
	}

	std::vector<const char*> instanceExtensions;
	std::vector<const char*> layerNames;
	if (IsInstanceExtensionAvailable(VK_KHR_SURFACE_EXTENSION_NAME))
	{
		instanceExtensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
	}
	if (IsInstanceExtensionAvailable(VK_KHR_WIN32_SURFACE_EXTENSION_NAME))
	{
		instanceExtensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
	}
	const RhiVulkanExtensionRequirements interposerRequirements = GetInterposerExtensionRequirements();
	for (const char* name : interposerRequirements.Instance)
	{
		if (IsInstanceExtensionAvailable(name))
		{
			instanceExtensions.push_back(name);
		}
	}

	#if ENGINE_GPU_VALIDATION
	if (IsLayerAvailable("VK_LAYER_KHRONOS_validation"))
	{
		layerNames.push_back("VK_LAYER_KHRONOS_validation");
	}
	else
	{
		SPDLOG_LOGGER_WARN(g_vulkanRhiLogger, "Vulkan validation requested, but VK_LAYER_KHRONOS_validation is unavailable.");
	}

	if (IsInstanceExtensionAvailable(VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
	{
		instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		m_bDebugUtilsEnabled = true;
	}
	else
	{
		SPDLOG_LOGGER_WARN(g_vulkanRhiLogger, "Vulkan debug utils extension is unavailable.");
	}
	#endif

	const VkApplicationInfo applicationInfo{
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pNext = nullptr,
		.pApplicationName = "Sparkle",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = "SparkleEngine",
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = VK_API_VERSION_1_3
	};

	const VkInstanceCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.pApplicationInfo = &applicationInfo,
		.enabledLayerCount = static_cast<std::uint32_t>(layerNames.size()),
		.ppEnabledLayerNames = layerNames.empty() ? nullptr : layerNames.data(),
		.enabledExtensionCount = static_cast<std::uint32_t>(instanceExtensions.size()),
		.ppEnabledExtensionNames = instanceExtensions.empty() ? nullptr : instanceExtensions.data()
	};

	const VkResult result = vkCreateInstance(&createInfo, nullptr, &m_instance);
	VulkanResult::RequireSuccess(result, "vkCreateInstance", g_vulkanRhiLogger);
}

void VulkanDevice::CreateDebugMessenger() noexcept
{
	m_debugMessenger.Initialize(m_instance);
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
	if (CVarPreferHighPerformanceAdapter.Get())
	{
		if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
		{
			return 300;
		}
		if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
		{
			return 200;
		}
	}
	else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
	{
		return 300;
	}

	return properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 10u : 100u;
}

static std::vector<VkPhysicalDevice> EnumeratePhysicalDevices(VkInstance instance)
{
	std::uint32_t deviceCount = 0;
	VkResult result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
	if (!VulkanResult::Succeeded(result) || deviceCount == 0)
	{
		Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, "No Vulkan physical devices were found.");
	}

	std::vector<VkPhysicalDevice> devices(deviceCount);
	result = vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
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
	if (candidate.Properties.apiVersion < VK_API_VERSION_1_3)
	{
		return false;
	}
	candidate.Features.pNext = &candidate.Features12;
	candidate.Features12.pNext = &candidate.Features13;
	vkGetPhysicalDeviceFeatures2(device, &candidate.Features);
	if (candidate.Features.features.shaderStorageImageReadWithoutFormat != VK_TRUE || candidate.Features.features.shaderStorageImageWriteWithoutFormat != VK_TRUE
		|| candidate.Features12.scalarBlockLayout != VK_TRUE)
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
	const bool bRequiredQueueMissingQueueTopology = !candidate.QueueTopology.Supports(RhiQueueType::Graphics) || !candidate.QueueTopology.Supports(RhiQueueType::Compute);
	const bool bRequiredQueueMissing = bRequiredQueueMissingQueueTopology || (!candidate.QueueTopology.Supports(RhiQueueType::Copy));

	if (bRequiredQueueMissing)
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
		if (InspectPhysicalDevice(device, candidate))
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
	if (candidates.empty())
	{
		Diagnostics::Fatal(g_vulkanRhiLogger,
		                   __FILE__,
		                   __LINE__,
		                   "No Vulkan 1.3 physical device exposes the required queues, timeline semaphores, synchronization2, scalar block layout, and formatless storage images.");
	}

	std::sort(candidates.begin(), candidates.end(), [](const PhysicalDeviceCandidate& lhs, const PhysicalDeviceCandidate& rhs) noexcept { return lhs.Score > rhs.Score; });

	PhysicalDeviceCandidate& selected = candidates.front();
	m_physicalDevice = selected.Device;
	m_queueTopology = std::move(selected.QueueTopology);
	m_adapterInfo = BuildAdapterInfo(selected.Properties);
	ApplySupportedFeatures(selected, m_featureStatus);

	VkPhysicalDeviceIDProperties identity{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
	VkPhysicalDeviceProperties2 properties{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &identity};
	vkGetPhysicalDeviceProperties2(m_physicalDevice, &properties);
	std::copy_n(identity.deviceLUID, VK_LUID_SIZE, m_adapterInfo.Luid.begin());
	m_adapterInfo.bLuidValid = identity.deviceLUIDValid == VK_TRUE;
}

void VulkanDevice::CreateLogicalDevice() noexcept
{
	const RhiVulkanExtensionRequirements interposerRequirements = GetInterposerExtensionRequirements();
	m_device = CreateVulkanLogicalDevice(m_physicalDevice, m_queueTopology, interposerRequirements.Device, m_featureStatus);
	CreateCommandQueues();
}

bool VulkanDevice::IsLayerAvailable(const char* layerName) noexcept
{
	std::uint32_t layerCount = 0;
	const VkResult countResult = vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
	if (!VulkanResult::Succeeded(countResult))
	{
		return false;
	}

	std::vector<VkLayerProperties> layers(layerCount);
	const VkResult propertiesResult = vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
	if (!VulkanResult::Succeeded(propertiesResult))
	{
		return false;
	}

	return std::any_of(layers.begin(), layers.end(), [layerName](const VkLayerProperties& layer) noexcept { return std::string_view(layer.layerName) == layerName; });
}

bool VulkanDevice::IsInstanceExtensionAvailable(const char* extensionName) noexcept
{
	std::uint32_t extensionCount = 0;
	const VkResult countResult = vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
	if (!VulkanResult::Succeeded(countResult))
	{
		return false;
	}

	std::vector<VkExtensionProperties> extensions(extensionCount);
	const VkResult propertiesResult = vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());
	if (!VulkanResult::Succeeded(propertiesResult))
	{
		return false;
	}

	return std::any_of(extensions.begin(), extensions.end(), [extensionName](const VkExtensionProperties& extension) noexcept { return std::string_view(extension.extensionName) == extensionName; });
}
