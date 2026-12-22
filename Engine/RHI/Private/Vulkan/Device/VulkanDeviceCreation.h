#pragma once

#include "Vulkan/VulkanIncludes.h"

class VulkanQueueTopology;
struct VulkanFeatureStatus;

VkDevice CreateVulkanLogicalDevice(
    VkPhysicalDevice physicalDevice,
    const VulkanQueueTopology& topology,
    VulkanFeatureStatus& status) noexcept;
