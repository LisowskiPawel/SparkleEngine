#include "Vulkan/Device/VulkanDeviceCreation.h"
#include "Vulkan/Device/VulkanDeviceExtensions.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include <algorithm>
#include <span>
#include <string_view>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDeviceLogger, "RHI.Vulkan");

static std::vector<VkDeviceQueueCreateInfo> BuildQueueCreateInfos(const VulkanQueueTopology& topology, std::vector<std::vector<float>>& queuePriorities)
{
	std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
	const std::span<const VulkanQueueFamilyRequest> familyRequests = topology.GetFamilyRequests();
	queueCreateInfos.reserve(familyRequests.size());
	queuePriorities.reserve(familyRequests.size());
	for (const VulkanQueueFamilyRequest& familyRequest : familyRequests)
	{
		queuePriorities.emplace_back(familyRequest.QueueCount, 1.0f);

		queueCreateInfos.push_back(
			VkDeviceQueueCreateInfo{
				.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
				.pNext = nullptr,
				.flags = 0,
				.queueFamilyIndex = familyRequest.FamilyIndex,
				.queueCount = familyRequest.QueueCount,
				.pQueuePriorities = queuePriorities.back().data()
			});
	}

	return queueCreateInfos;
}

static std::vector<const char*> SelectDeviceExtensions(std::span<const VkExtensionProperties> available, std::span<const char* const> interposerExtensions, VulkanFeatureStatus& status)
{
	status.bEnabledMemoryBudget = VulkanDeviceExtensions::Contains(available, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
	std::vector<const char*> deviceExtensions;
	if (VulkanDeviceExtensions::Contains(available, VK_KHR_SWAPCHAIN_EXTENSION_NAME))
	{
		deviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
	}
	if (status.bEnabledMemoryBudget)
	{
		deviceExtensions.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
	}
	if (status.RayTracing.bEnabledAccelerationStructure)
	{
		deviceExtensions.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
		deviceExtensions.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
		if (status.RayTracing.bEnabledInlineRayQuery)
		{
			deviceExtensions.push_back(VK_KHR_RAY_QUERY_EXTENSION_NAME);
		}
		if (status.RayTracing.bEnabledRayTracingPipeline)
		{
			deviceExtensions.push_back(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME);
		}
	}
	for (const char* name : interposerExtensions)
	{
		// Core bufferDeviceAddress is enabled, which excludes the EXT extension (VUID-VkDeviceCreateInfo-pNext-04748).
		const std::string_view extension = name;
		const bool bCoreFeature = extension == VK_EXT_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME;
		const bool bListed = std::ranges::find(deviceExtensions, extension, [](const char* enabled) { return std::string_view(enabled); }) != deviceExtensions.end();
		if (!bCoreFeature && !bListed && VulkanDeviceExtensions::Contains(available, extension))
		{
			deviceExtensions.push_back(name);
		}
	}
	return deviceExtensions;
}

// The feature chain points into this assembly; it must stay at one address through device creation.
class VulkanDeviceFeatures final
{
public:
	explicit VulkanDeviceFeatures(const VulkanFeatureStatus& status) noexcept
	{
		EnableCoreFeatures(status);
		m_features.pNext = &m_features12;
		m_features12.pNext = &m_features13;
		EnableVulkan12Features(status);
		EnableVulkan13Features(status);
		EnableRayTracingFeatures(status);
	}

	VulkanDeviceFeatures(const VulkanDeviceFeatures&) = delete;
	VulkanDeviceFeatures& operator=(const VulkanDeviceFeatures&) = delete;
	VulkanDeviceFeatures(VulkanDeviceFeatures&&) = delete;
	VulkanDeviceFeatures& operator=(VulkanDeviceFeatures&&) = delete;

	VkPhysicalDeviceFeatures2& Get() noexcept { return m_features; }

private:
	void EnableCoreFeatures(const VulkanFeatureStatus& status) noexcept
	{
		m_features.features.samplerAnisotropy = status.bEnabledSamplerAnisotropy ? VK_TRUE : VK_FALSE;
		m_features.features.fillModeNonSolid = status.bSupportsFillModeNonSolid ? VK_TRUE : VK_FALSE;
		m_features.features.shaderInt64 = status.bSupportsShaderInt64 ? VK_TRUE : VK_FALSE;
		m_features.features.shaderFloat64 = status.bEnabledShaderFloat64 ? VK_TRUE : VK_FALSE;
		m_features.features.shaderStorageImageReadWithoutFormat = VK_TRUE;
		m_features.features.shaderStorageImageWriteWithoutFormat = VK_TRUE;
	}

	void EnableVulkan12Features(const VulkanFeatureStatus& status) noexcept
	{
		m_features12.scalarBlockLayout = VK_TRUE;
		m_features12.hostQueryReset = status.bEnabledHostQueryReset ? VK_TRUE : VK_FALSE;
		m_features12.timelineSemaphore = VK_TRUE;
		m_features12.shaderSampledImageArrayNonUniformIndexing = status.bNonUniformSampledImagesEnabled ? VK_TRUE : VK_FALSE;
		m_features12.descriptorBindingPartiallyBound = status.bEnabledPartiallyBoundDescriptorArrays ? VK_TRUE : VK_FALSE;
		m_features12.descriptorIndexing = status.bSupportsDescriptorIndexing ? VK_TRUE : VK_FALSE;
	}

	void EnableVulkan13Features(const VulkanFeatureStatus& status) noexcept
	{
		m_features13.synchronization2 = VK_TRUE;
		m_features13.dynamicRendering = status.bSupportsDynamicRendering ? VK_TRUE : VK_FALSE;
		m_features13.shaderDemoteToHelperInvocation = status.bSupportsShaderDemoteToHelperInvocation ? VK_TRUE : VK_FALSE;
	}

	void EnableRayTracingFeatures(const VulkanFeatureStatus& status) noexcept
	{
		if (!status.RayTracing.bEnabledAccelerationStructure)
		{
			return;
		}
		m_features12.bufferDeviceAddress = VK_TRUE;
		m_accelerationStructure.accelerationStructure = VK_TRUE;
		m_features13.pNext = &m_accelerationStructure;
		void** next = &m_accelerationStructure.pNext;
		if (status.RayTracing.bEnabledRayTracingPipeline)
		{
			m_rayTracingPipeline.rayTracingPipeline = VK_TRUE;
			*next = &m_rayTracingPipeline;
			next = &m_rayTracingPipeline.pNext;
		}
		if (status.RayTracing.bEnabledInlineRayQuery)
		{
			m_rayQuery.rayQuery = VK_TRUE;
			*next = &m_rayQuery;
		}
	}

	VkPhysicalDeviceFeatures2 m_features{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
	VkPhysicalDeviceVulkan12Features m_features12{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
	VkPhysicalDeviceVulkan13Features m_features13{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
	VkPhysicalDeviceAccelerationStructureFeaturesKHR m_accelerationStructure{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
	VkPhysicalDeviceRayTracingPipelineFeaturesKHR m_rayTracingPipeline{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
	VkPhysicalDeviceRayQueryFeaturesKHR m_rayQuery{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
};

VkDevice CreateVulkanLogicalDevice(
	VkPhysicalDevice physicalDevice,
	const VulkanQueueTopology& topology,
	std::span<const char* const> interposerExtensions,
	VulkanFeatureStatus& status) noexcept
{
	std::vector<std::vector<float>> queuePriorities;
	const std::vector<VkDeviceQueueCreateInfo> queueCreateInfos = BuildQueueCreateInfos(topology, queuePriorities);
	const auto available = VulkanDeviceExtensions::Read(physicalDevice);
	status.RayTracing = VulkanRayTracingFeatureQuery::Query(physicalDevice, available);
	std::vector<const char*> deviceExtensions = SelectDeviceExtensions(available, interposerExtensions, status);
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrashConfiguration gpuCrash(physicalDevice, available, deviceExtensions);
	#endif
	VulkanDeviceFeatures features(status);
	VkDevice device = VK_NULL_HANDLE;

	VkDeviceCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &features.Get(),
		.flags = 0,
		.queueCreateInfoCount = static_cast<std::uint32_t>(queueCreateInfos.size()),
		.pQueueCreateInfos = queueCreateInfos.data(),
		.enabledLayerCount = 0,
		.ppEnabledLayerNames = nullptr,
		.enabledExtensionCount = static_cast<std::uint32_t>(deviceExtensions.size()),
		.ppEnabledExtensionNames = deviceExtensions.empty() ? nullptr : deviceExtensions.data(),
		.pEnabledFeatures = nullptr
	};
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	gpuCrash.Attach(createInfo, features.Get());
	#endif

	const VkResult result = vkCreateDevice(physicalDevice, &createInfo, nullptr, &device);
	VulkanResult::RequireSuccess(result, "vkCreateDevice", g_vulkanDeviceLogger);

	return device;
}
