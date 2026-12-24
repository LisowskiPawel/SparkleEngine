#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanRenderCommandList.h"

#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRenderCommandListLogger, "RHI.Vulkan.CommandList");

void VulkanRenderCommandList::CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept
{
	const VulkanRecordingResource destination = PrepareResource(destinationResource);
	const VulkanRecordingResource source = PrepareResource(sourceResource);
	if (destination.ResourceKind != source.ResourceKind)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan CopyResource requires two resources of the same kind.");
	}

	if (destination.ResourceKind == VulkanGpuAllocationResourceKind::Buffer)
	{
		if (destination.ResourceSizeInBytes != source.ResourceSizeInBytes)
		{
			Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan CopyResource requires equal buffer sizes.");
		}
		const VkBufferCopy copyRegion{.size = destination.ResourceSizeInBytes};
		vkCmdCopyBuffer(m_commandBuffer, source.Buffer, destination.Buffer, 1, &copyRegion);
		return;
	}

	const VkExtent3D& extent = destination.Extent;
	const bool bPlaneExtentsMatch = extent.width == source.Extent.width && extent.height == source.Extent.height;
	const bool bExtentsMatch = bPlaneExtentsMatch && extent.depth == source.Extent.depth;
	if (!bExtentsMatch || destination.AspectMask != source.AspectMask)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan CopyResource requires equal image extents and aspect masks.");
	}
	const VkImageSubresourceLayers layers{.aspectMask = source.AspectMask, .layerCount = 1};
	const VkImageCopy copyRegion{.srcSubresource = layers, .dstSubresource = layers, .extent = extent};
	vkCmdCopyImage(m_commandBuffer, source.Image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, destination.Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
}

void VulkanRenderCommandList::AliasResource(RhiResourceHandle beforeResource, RhiResourceHandle afterResource) noexcept
{
	if (!beforeResource || !afterResource)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan aliasing barriers require two valid resources.");
	}

	TrackResource(beforeResource);
	TrackResource(afterResource);
	EndRasterPass();

	const VulkanResourceStateMapping before{.StageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .AccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT};
	const VulkanResourceStateMapping after{.StageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .AccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT};
	RecordVulkanMemoryBarrier(m_commandBuffer, before, after);
}

void VulkanRenderCommandList::TransitionResource(RhiResourceHandle resource, ResourceState before, ResourceState after) noexcept
{
	if (before == after)
	{
		return;
	}

	const VulkanRecordingResource native = PrepareResource(resource);
	const auto source = VulkanTypeConversions::ToResourceStateMapping(before, m_queueType);
	const auto destination = VulkanTypeConversions::ToResourceStateMapping(after, m_queueType);
	const bool bBuffer = native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	const auto unsupportedTarget = bBuffer ? VulkanTransitionTargets::ImageOnly : VulkanTransitionTargets::BufferOnly;
	if (source.Targets == unsupportedTarget || destination.Targets == unsupportedTarget)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan transition uses a state that does not apply to its resource kind.");
	}

	if (bBuffer)
	{
		RecordVulkanBufferTransition(m_commandBuffer, native.Buffer, native.ResourceSizeInBytes, source, destination);
		return;
	}
	const VkImageSubresourceRange range{.aspectMask = native.AspectMask, .levelCount = VK_REMAINING_MIP_LEVELS, .layerCount = VK_REMAINING_ARRAY_LAYERS};
	RecordVulkanImageTransition(m_commandBuffer, native.Image, range, source, destination);
}

void VulkanRenderCommandList::UnorderedAccessBarrier(RhiResourceHandle resource) noexcept
{
	const VulkanRecordingResource native = PrepareResource(resource);
	VulkanResourceStateMapping source{.StageMask = GetShaderStages(), .AccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT};
	VulkanResourceStateMapping destination{.StageMask = source.StageMask, .AccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT};
	if (native.AccelerationStructure != VK_NULL_HANDLE)
	{
		source = {.StageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
		destination = {.StageMask = source.StageMask | GetShaderStages(), .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
	}
	RecordVulkanMemoryBarrier(m_commandBuffer, source, destination);
}

VkPipelineStageFlags2 VulkanRenderCommandList::GetShaderStages() const noexcept
{
	constexpr VkPipelineStageFlags2 computeStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
	return m_queueType == ERhiQueueType::Graphics ? computeStage | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT : computeStage;
}

VulkanRecordingResource VulkanRenderCommandList::PrepareResource(RhiResourceHandle resource) noexcept
{
	VulkanRecordingResource native;
	if (!ResolveResource(resource, native))
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command references a resource that is not registered for command recording.");
	}
	TrackResource(resource);
	EndRasterPass();
	return native;
}

bool VulkanRenderCommandList::ResolveResource(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept
{
	return m_memoryAllocator.ResolveRecordingResource(resource, IsCoordinatorRecording(), outResource) || m_descriptorService.ResolveRegisteredImageResource(resource, outResource);
}

VkBuffer VulkanRenderCommandList::ResolveVertexInputBuffer(RhiResourceHandle resource) const noexcept
{
	VulkanRecordingResource buffer;
	if (!ResolveResource(resource, buffer) || buffer.Buffer == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan vertex input references an unavailable buffer.");
	}
	return buffer.Buffer;
}
