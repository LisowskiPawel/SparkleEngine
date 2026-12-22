#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <span>

struct VulkanRayTracingFeatureStatus final
{
	bool bEnabledAccelerationStructure = false;
	bool bEnabledInlineRayQuery = false;
	bool bEnabledRayTracingPipeline = false;
};

namespace VulkanRayTracingFeatureQuery
{
	VulkanRayTracingFeatureStatus Query(VkPhysicalDevice physicalDevice, std::span<const VkExtensionProperties> extensions) noexcept;
}
