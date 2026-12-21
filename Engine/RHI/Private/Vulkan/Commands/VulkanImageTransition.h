#pragma once

#include "Vulkan/VulkanTypeConversions.h"

inline void RecordVulkanImageTransition(
	VkCommandBuffer commandBuffer,
	VkImage image,
	const VkImageSubresourceRange& range,
	const VulkanResourceStateMapping& source,
	const VulkanResourceStateMapping& destination) noexcept
{
	const VkImageMemoryBarrier2 barrier{
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = source.StageMask,
		.srcAccessMask = source.AccessMask,
		.dstStageMask = destination.StageMask,
		.dstAccessMask = destination.AccessMask,
		.oldLayout = source.ImageLayout,
		.newLayout = destination.ImageLayout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = image,
		.subresourceRange = range
	};
	const VkDependencyInfo dependency{.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier};
	vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
