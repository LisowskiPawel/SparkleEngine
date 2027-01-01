// Records Vulkan copies and barriers and resolves the resources that commands name.

#include "Vulkan/Commands/VulkanCommandList.h"

#include "Formats/PixelFormatLayout.h"
#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandListLogger, "RHI.Vulkan.CommandList");

void VulkanCommandList::RecordCopy(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept
{
	EndRasterPass();
	const VulkanRecordingResource destination = RequireResource(destinationResource);
	const VulkanRecordingResource source = RequireResource(sourceResource);
	const bool bResourceKindDiffers = destination.ResourceKind != source.ResourceKind;
	if (bResourceKindDiffers)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan CopyResource requires two resources of the same kind.");
	}

	const bool bIsBuffer = destination.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	if (bIsBuffer)
	{
		const bool bResourceSizeInBytesDiffers = destination.ResourceSizeInBytes != source.ResourceSizeInBytes;
		if (bResourceSizeInBytesDiffers)
		{
			Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan CopyResource requires equal buffer sizes.");
		}

		const VkBufferCopy copyRegion{.size = destination.ResourceSizeInBytes};
		vkCmdCopyBuffer(m_commandBuffer, source.Buffer, destination.Buffer, 1, &copyRegion);
		return;
	}

	const VkExtent3D& extent = destination.Extent;
	const bool bPlaneExtentsMatch = extent.width == source.Extent.width && extent.height == source.Extent.height;
	const bool bExtentsMatch = bPlaneExtentsMatch && extent.depth == source.Extent.depth;
	const bool bIncompatibleImages = !bExtentsMatch || destination.AspectMask != source.AspectMask;
	if (bIncompatibleImages)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan CopyResource requires equal image extents and aspect masks.");
	}

	const VkImageSubresourceLayers layers{.aspectMask = source.AspectMask, .layerCount = 1};
	const VkImageCopy copyRegion{.srcSubresource = layers, .dstSubresource = layers, .extent = extent};
	vkCmdCopyImage(m_commandBuffer, source.Image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, destination.Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
}

void VulkanCommandList::RecordTextureToBufferCopy(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept
{
	EndRasterPass();
	const VulkanRecordingResource source = RequireResource(sourceTexture);
	const VkBuffer destination = RequireBuffer(destinationBuffer);

	const VkBufferImageCopy region{
		.bufferRowLength = layout.RowPitchInBytes / PixelFormatBytesPerTexel(layout.Format),
		.imageSubresource = {.aspectMask = source.AspectMask, .layerCount = 1},
		.imageExtent = {.width = layout.Width, .height = layout.Height, .depth = 1}};
	vkCmdCopyImageToBuffer(m_commandBuffer, source.Image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, destination, 1, &region);

	// Waiting for the submission orders the copy before the CPU, but only a barrier makes its bytes visible there.
	const VulkanResourceStateMapping written{.StageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, .AccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT};
	const VulkanResourceStateMapping read{.StageMask = VK_PIPELINE_STAGE_2_HOST_BIT, .AccessMask = VK_ACCESS_2_HOST_READ_BIT};
	RecordVulkanBufferTransition(m_commandBuffer, destination, VK_WHOLE_SIZE, written, read);
}

void VulkanCommandList::RecordTransition(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept
{
	EndRasterPass();
	const VulkanRecordingResource native = RequireResource(resource);
	const auto source = VulkanTypeConversions::ToResourceStateMapping(before, m_queueType);
	const auto destination = VulkanTypeConversions::ToResourceStateMapping(after, m_queueType);
	const bool bBuffer = native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	const auto unsupportedTarget = bBuffer ? VulkanTransitionTargets::ImageOnly : VulkanTransitionTargets::BufferOnly;
	const bool bUnsupportedTarget = source.Targets == unsupportedTarget || destination.Targets == unsupportedTarget;
	if (bUnsupportedTarget)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan transition uses a state that does not apply to its resource kind.");
	}

	if (bBuffer)
	{
		RecordVulkanBufferTransition(m_commandBuffer, native.Buffer, native.ResourceSizeInBytes, source, destination);
		return;
	}

	const VkImageSubresourceRange range{.aspectMask = native.AspectMask, .levelCount = VK_REMAINING_MIP_LEVELS, .layerCount = VK_REMAINING_ARRAY_LAYERS};
	RecordVulkanImageTransition(m_commandBuffer, native.Image, range, source, destination);
}

void VulkanCommandList::RecordUnorderedAccessBarrier(RhiResourceHandle resource) noexcept
{
	EndRasterPass();
	const VulkanRecordingResource native = RequireResource(resource);
	VulkanResourceStateMapping source{.StageMask = GetShaderStages(), .AccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT};
	VulkanResourceStateMapping destination{.StageMask = source.StageMask, .AccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT};
	const bool bHasAccelerationStructure = native.AccelerationStructure != VK_NULL_HANDLE;
	if (bHasAccelerationStructure)
	{
		source = {.StageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
		destination = {.StageMask = source.StageMask | GetShaderStages(), .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
	}

	RecordVulkanMemoryBarrier(m_commandBuffer, source, destination);
}

VkPipelineStageFlags2 VulkanCommandList::GetShaderStages() const noexcept
{
	constexpr VkPipelineStageFlags2 computeStages = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
	const auto shaderStages = m_queueType == RhiQueueType::Graphics ? computeStages | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT : computeStages;
	return shaderStages;
}

VulkanRecordingResource VulkanCommandList::RequireResource(RhiResourceHandle resource) const noexcept
{
	VulkanRecordingResource native;
	const bool bResolveResource = static_cast<bool>(ResolveResource(resource, native));
	if (!bResolveResource)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan command references a resource that is not registered for command recording.");
	}

	return native;
}

bool VulkanCommandList::ResolveResource(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept
{
	const bool bRecordingOnCoordinator = IsCoordinatorRecording();
	const bool bResource = m_memoryAllocator.ResolveRecordingResource(resource, bRecordingOnCoordinator, outResource);
	return bResource;
}

VkBuffer VulkanCommandList::RequireBuffer(RhiResourceHandle resource) const noexcept
{
	const VkBuffer buffer = RequireResource(resource).Buffer;
	const bool bMissingBuffer = buffer == VK_NULL_HANDLE;
	if (bMissingBuffer)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan command requires a buffer but was given an image.");
	}

	return buffer;
}
