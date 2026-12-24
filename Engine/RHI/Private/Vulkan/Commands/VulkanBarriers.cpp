#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanBarriers.h"

#include "Vulkan/VulkanTypeConversions.h"

void RecordVulkanMemoryBarrier(VkCommandBuffer commandBuffer, const VulkanResourceStateMapping& source, const VulkanResourceStateMapping& destination) noexcept
{
	const VkMemoryBarrier2 barrier{
	    .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
	    .srcStageMask = source.StageMask,
	    .srcAccessMask = source.AccessMask,
	    .dstStageMask = destination.StageMask,
	    .dstAccessMask = destination.AccessMask};
	const VkDependencyInfo dependency{.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &barrier};
	vkCmdPipelineBarrier2(commandBuffer, &dependency);
}

void RecordVulkanBufferTransition(
    VkCommandBuffer commandBuffer,
    VkBuffer buffer,
    VkDeviceSize sizeInBytes,
    const VulkanResourceStateMapping& source,
    const VulkanResourceStateMapping& destination) noexcept
{
	const VkBufferMemoryBarrier2 barrier{
	    .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
	    .srcStageMask = source.StageMask,
	    .srcAccessMask = source.AccessMask,
	    .dstStageMask = destination.StageMask,
	    .dstAccessMask = destination.AccessMask,
	    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
	    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
	    .buffer = buffer,
	    .size = sizeInBytes};
	const VkDependencyInfo dependency{.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .bufferMemoryBarrierCount = 1, .pBufferMemoryBarriers = &barrier};
	vkCmdPipelineBarrier2(commandBuffer, &dependency);
}

void RecordVulkanImageTransition(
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
	    .subresourceRange = range};
	const VkDependencyInfo dependency{.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier};
	vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
