// Records the Vulkan copies that move staged data into buffers and textures.

#include "Vulkan/Resources/VulkanStagingUploader.h"

#include "Core/Public/Math/MathUtils.h"
#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <vector>

static constexpr VulkanResourceStateMapping kCopyDestination{
	.StageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
	.AccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
	.ImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};

static const VulkanRecordingResource& GetNativeResource(const GpuAllocationRecord& record) noexcept
{
	auto& nativeResource = static_cast<const VulkanGpuAllocationRecord&>(record).Native;
	return nativeResource;
}

static VkCommandBuffer GetNativeCommandBuffer(const RhiCommandList& commandList) noexcept
{
	auto nativeCommandBuffer = static_cast<const VulkanCommandList&>(commandList).GetVulkanCommandBuffer();
	return nativeCommandBuffer;
}

// A copy must start at a multiple of four bytes and of the texel block; slices are whole blocks, so only the first rule
// can need padding.
static VkDeviceSize PlaceSubresource(VkDeviceSize usedBytes) noexcept
{
	auto placeSubresource = MathUtils::AlignUp(usedBytes, VkDeviceSize{4});
	return placeSubresource;
}

std::uint64_t VulkanStagingUploader::GetBufferCapacity(const GpuAllocationRecord& destination) const noexcept
{
	const VulkanRecordingResource& buffer = GetNativeResource(destination);
	const auto bufferCapacity = buffer.Buffer != VK_NULL_HANDLE ? buffer.ResourceSizeInBytes : 0;
	return bufferCapacity;
}

void VulkanStagingUploader::RecordBufferUpload(
	RhiCommandList& commandList,
	const GpuAllocationRecord& destination,
	const GpuAllocationRecord& staging,
	std::uint64_t sizeInBytes,
	RhiResourceState finalState) noexcept
{
	const VkCommandBuffer commandBuffer = GetNativeCommandBuffer(commandList);
	const VkBuffer buffer = GetNativeResource(destination).Buffer;
	const VkBufferCopy region{.size = sizeInBytes};
	vkCmdCopyBuffer(commandBuffer, GetNativeResource(staging).Buffer, buffer, 1, &region);

	const VulkanResourceStateMapping finalMapping = VulkanTypeConversions::ToResourceStateMapping(finalState);
	RecordVulkanBufferTransition(commandBuffer, buffer, sizeInBytes, kCopyDestination, finalMapping);
}

std::uint64_t VulkanStagingUploader::GetTextureStagingSize(const GpuAllocationRecord& destination, const RhiTextureUploadDesc& textureUpload) const noexcept
{
	const bool bMissingGetNativeResource = GetNativeResource(destination).Image == VK_NULL_HANDLE;
	if (bMissingGetNativeResource)
	{
		return 0;
	}

	VkDeviceSize stagingSize = 0;
	for (const RhiTextureMipUploadData& mip : textureUpload.Subresources)
	{
		stagingSize = PlaceSubresource(stagingSize) + mip.SlicePitch;
	}

	return stagingSize;
}

bool VulkanStagingUploader::RecordTextureUpload(
	RhiCommandList& commandList,
	const GpuAllocationRecord& destination,
	const GpuAllocationRecord& staging,
	const RhiTextureUploadDesc& textureUpload,
	RhiResourceState finalState)
{
	std::vector<VkBufferImageCopy> regions;
	const auto subresourceCount = textureUpload.GetSubresourceCount();
	regions.reserve(subresourceCount);
	const auto payload = textureUpload.GetPayload();
	std::span<const std::byte> texels = std::as_bytes(payload);
	VkDeviceSize usedBytes = 0;
	for (std::uint32_t index = 0; index < textureUpload.GetSubresourceCount(); ++index)
	{
		const RhiTextureMipUploadData& mip = textureUpload.Subresources[index];
		const VkDeviceSize offset = PlaceSubresource(usedBytes);
		const bool bWriteBuffer = m_memoryAllocator.WriteBuffer(staging, offset, texels.first(mip.SlicePitch));
		if (!bWriteBuffer)
		{
			return false;
		}

		regions.push_back(
			{.bufferOffset = offset,
				.imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = index % textureUpload.MipCount, .baseArrayLayer = index / textureUpload.MipCount, .layerCount = 1},
				.imageExtent = {.width = mip.Width, .height = mip.Height, .depth = 1}});
		usedBytes = offset + mip.SlicePitch;
		texels = texels.subspan(mip.SlicePitch);
	}

	const VkCommandBuffer commandBuffer = GetNativeCommandBuffer(commandList);
	const VkImage image = GetNativeResource(destination).Image;
	const VkImageSubresourceRange range{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = textureUpload.MipCount, .layerCount = textureUpload.ArraySize};
	const VulkanResourceStateMapping finalMapping = VulkanTypeConversions::ToResourceStateMapping(finalState);
	RecordVulkanImageTransition(commandBuffer, image, range, {}, kCopyDestination);
	auto* const regionsData = regions.data();
	vkCmdCopyBufferToImage(commandBuffer, GetNativeResource(staging).Buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, static_cast<std::uint32_t>(regions.size()), regionsData);
	RecordVulkanImageTransition(commandBuffer, image, range, kCopyDestination, finalMapping);

	return true;
}
