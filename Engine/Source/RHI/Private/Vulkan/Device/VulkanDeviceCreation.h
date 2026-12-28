// Creates the Vulkan logical device with the queues, extensions and features that the engine uses.

#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <span>

class VulkanQueueTopology;
struct VulkanFeatureStatus;

VkDevice CreateVulkanLogicalDevice(VkPhysicalDevice physicalDevice, const VulkanQueueTopology& topology, std::span<const char* const> interposerExtensions, VulkanFeatureStatus& status) noexcept;
