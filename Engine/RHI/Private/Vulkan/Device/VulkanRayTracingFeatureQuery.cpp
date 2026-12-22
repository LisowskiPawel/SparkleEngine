#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanRayTracingFeatureQuery.h"
#include "Vulkan/Device/VulkanDeviceExtensions.h"

VulkanRayTracingFeatureStatus VulkanRayTracingFeatureQuery::Query(VkPhysicalDevice physicalDevice, std::span<const VkExtensionProperties> extensions) noexcept
{
	const bool bAccelerationStructure = VulkanDeviceExtensions::Contains(extensions, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
	const bool bDeferredHostOperations = VulkanDeviceExtensions::Contains(extensions, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
	if (!bAccelerationStructure || !bDeferredHostOperations)
	{
		return {};
	}

	const bool bRayPipeline = VulkanDeviceExtensions::Contains(extensions, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME);
	const bool bRayQuery = VulkanDeviceExtensions::Contains(extensions, VK_KHR_RAY_QUERY_EXTENSION_NAME);

	VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
	VkPhysicalDeviceVulkan12Features features12{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &accelerationStructureFeatures};
	VkPhysicalDeviceFeatures2 features{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &features12};
	VkPhysicalDeviceRayTracingPipelineFeaturesKHR rayTracingPipelineFeatures{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
	VkPhysicalDeviceRayQueryFeaturesKHR rayQueryFeatures{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};

	void** next = &accelerationStructureFeatures.pNext;
	if (bRayPipeline)
	{
		*next = &rayTracingPipelineFeatures;
		next = &rayTracingPipelineFeatures.pNext;
	}
	if (bRayQuery)
	{
		*next = &rayQueryFeatures;
	}

	vkGetPhysicalDeviceFeatures2(physicalDevice, &features);
	const bool bAccelerationEnabled = features12.bufferDeviceAddress == VK_TRUE && accelerationStructureFeatures.accelerationStructure == VK_TRUE;
	return VulkanRayTracingFeatureStatus{
		.bEnabledAccelerationStructure = bAccelerationEnabled,
		.bEnabledInlineRayQuery = bAccelerationEnabled && rayQueryFeatures.rayQuery == VK_TRUE,
		.bEnabledRayTracingPipeline = bAccelerationEnabled && rayTracingPipelineFeatures.rayTracingPipeline == VK_TRUE
	};
}
