// Records the Vulkan barriers that move a resource between two uses.

#pragma once

#include "Vulkan/VulkanIncludes.h"

struct VulkanResourceStateMapping;

void RecordVulkanMemoryBarrier(VkCommandBuffer commandBuffer, const VulkanResourceStateMapping& source, const VulkanResourceStateMapping& destination) noexcept;

void RecordVulkanBufferTransition(
	VkCommandBuffer commandBuffer,
	VkBuffer buffer,
	VkDeviceSize sizeInBytes,
	const VulkanResourceStateMapping& source,
	const VulkanResourceStateMapping& destination) noexcept;

void RecordVulkanImageTransition(
	VkCommandBuffer commandBuffer,
	VkImage image,
	const VkImageSubresourceRange& range,
	const VulkanResourceStateMapping& source,
	const VulkanResourceStateMapping& destination) noexcept;
