#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <string>
#include <vector>

class VulkanQueueTopology;
struct VulkanFeatureStatus;

VkDevice CreateVulkanLogicalDevice(
    VkPhysicalDevice physicalDevice,
    const VulkanQueueTopology& topology,
    VulkanFeatureStatus& status,
    std::vector<std::string>& enabledExtensions) noexcept;
