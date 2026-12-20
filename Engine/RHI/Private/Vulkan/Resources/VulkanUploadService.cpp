#include "Vulkan/Resources/VulkanUploadService.h"

#include "Commands/RenderCommandList.h"
#include "Vulkan/Commands/VulkanRenderCommandList.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Commands/VulkanImageTransition.h"

#include <cstring>
#include <utility>
#include <span>
#include <vector>

VkDeviceSize VulkanUploadService::AlignTextureUploadOffset(VkDeviceSize offset) noexcept
{
	return (offset + TextureUploadAlignment - 1u) & ~(TextureUploadAlignment - 1u);
}

std::uint64_t VulkanUploadService::CalculateTextureUploadBytes(const RhiTextureUploadDesc& textureUpload) noexcept
{
	VkDeviceSize offset = 0;
	for (const auto& mip : textureUpload.Subresources)
	{
		offset = AlignTextureUploadOffset(offset) + mip.SlicePitch;
	}
	return offset;
}

void VulkanUploadService::CopyTextureUploadData(const RhiTextureUploadDesc& textureUpload, std::span<std::uint8_t> destination, std::vector<VkBufferImageCopy>& regions) noexcept
{
	VkDeviceSize offset = 0;
	auto bytes = textureUpload.GetPayload();
	for (std::uint32_t index = 0; index < textureUpload.GetSubresourceCount(); ++index)
	{
		const auto& mip = textureUpload.Subresources[index];
		offset = AlignTextureUploadOffset(offset);
		std::memcpy(destination.data() + offset, bytes.data(), mip.SlicePitch);
		bytes = bytes.subspan(mip.SlicePitch);

		const auto mipIndex = index % textureUpload.MipCount;
		const auto layer = index / textureUpload.MipCount;
		regions.push_back(
			VkBufferImageCopy{
				.bufferOffset = offset,
				.imageSubresource = VkImageSubresourceLayers{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = mipIndex, .baseArrayLayer = layer, .layerCount = 1},
				.imageExtent = VkExtent3D{.width = mip.Width, .height = mip.Height, .depth = 1}
			});
		offset += mip.SlicePitch;
	}
}

static VulkanRenderCommandList* GetUploadCommandList(RenderCommandList& commandList) noexcept
{
	if (commandList.GetBackendApi() != ERhiBackendApi::Vulkan)
	{
		return nullptr;
	}
	auto& native = static_cast<VulkanRenderCommandList&>(commandList);
	const bool bRecording = native.IsRecording() && native.IsCoordinatorRecording();
	return bRecording && native.GetVulkanCommandBuffer() != VK_NULL_HANDLE ? &native : nullptr;
}

VulkanUploadService::VulkanUploadService(VulkanGpuMemoryAllocator& memoryAllocator) :
	m_memoryAllocator(memoryAllocator)
{
}

VulkanUploadService::~VulkanUploadService() noexcept = default;

bool VulkanUploadService::UploadBuffer(RenderCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, ResourceState finalState, std::wstring_view debugName)
{
	auto* native = GetUploadCommandList(commandList);
	const auto* record = GetVulkanGpuAllocationRecord(destination);
	if (!native || !record || record->Native.Buffer == VK_NULL_HANDLE || data.empty())
	{
		return false;
	}
	if (data.size() > record->Native.ResourceSizeInBytes)
	{
		return false;
	}

	const auto stagingName = debugName.empty() ? L"BufferUpload" : debugName;
	auto staging = CreateStagingBuffer(data.size(), stagingName);
	if (!staging || !m_memoryAllocator.WriteAllocation(*staging, data.data(), data.size()))
	{
		return false;
	}

	RecordBufferUpload(*native, *record, *staging, data.size(), finalState);
	RetireStaging(*native, *record, std::move(staging));
	return true;
}

bool VulkanUploadService::UploadTexture(
	RenderCommandList& commandList,
	RhiOwnedResourceHandle destination,
	const RhiTextureUploadDesc& textureUpload,
	ResourceState finalState,
	std::wstring_view debugName)
{
	auto* native = GetUploadCommandList(commandList);
	const auto* record = GetVulkanGpuAllocationRecord(destination);
	if (!native || !record || record->Native.Image == VK_NULL_HANDLE || !textureUpload.IsValid())
	{
		return false;
	}

	std::vector<VkBufferImageCopy> regions;
	regions.reserve(textureUpload.GetSubresourceCount());
	const auto stagingBytes = CalculateTextureUploadBytes(textureUpload);
	const auto stagingName = debugName.empty() ? L"TextureUpload" : debugName;
	auto staging = CreateStagingBuffer(stagingBytes, stagingName);
	if (!staging)
	{
		return false;
	}
	auto* mapped = static_cast<std::uint8_t*>(m_memoryAllocator.MapUploadPage(*staging));
	if (!mapped)
	{
		return false;
	}

	CopyTextureUploadData(textureUpload, std::span(mapped, static_cast<std::size_t>(stagingBytes)), regions);
	if (!m_memoryAllocator.FlushUploadPage(*staging, 0, stagingBytes))
	{
		return false;
	}

	RecordTextureUpload(*native, *record, *staging, textureUpload, regions, finalState);
	RetireStaging(*native, *record, std::move(staging));
	return true;
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanUploadService::CreateStagingBuffer(VkDeviceSize size, std::wstring_view debugName)
{
	const VkBufferCreateInfo desc{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = size,
		.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE
	};
	return m_memoryAllocator.CreateBuffer(desc, RhiMemoryCategory::Upload, RhiMemoryResidencyClass::HostUpload, debugName);
}

void VulkanUploadService::RetireStaging(VulkanRenderCommandList& commandList, const VulkanGpuAllocationRecord& destination, std::unique_ptr<VulkanGpuAllocationRecord> staging) noexcept
{
	commandList.TrackResource(GetVulkanResourceHandle(destination));
	commandList.TrackResource(GetVulkanResourceHandle(*staging));
	m_memoryAllocator.QueueDestroyResource(std::move(staging));
}

void VulkanUploadService::RecordBufferUpload(
	VulkanRenderCommandList& commandList,
	const VulkanGpuAllocationRecord& destination,
	const VulkanGpuAllocationRecord& stagingResource,
	std::uint64_t sizeInBytes,
	ResourceState finalState) noexcept
{
	const VkCommandBuffer commandBuffer = commandList.GetVulkanCommandBuffer();
	const VkBufferCopy region{.srcOffset = 0, .dstOffset = 0, .size = sizeInBytes};
	vkCmdCopyBuffer(commandBuffer, stagingResource.Native.Buffer, destination.Native.Buffer, 1, &region);

	const ResourceState submittedFinalState = commandList.GetQueueType() == ERhiQueueType::Copy ? ResourceState::Common : finalState;
	const VulkanResourceStateMapping finalStateMapping = VulkanTypeConversions::ToResourceStateMapping(submittedFinalState);

	const VkBufferMemoryBarrier2 barrier{
		.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
		.pNext = nullptr,
		.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
		.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
		.dstStageMask = finalStateMapping.StageMask,
		.dstAccessMask = finalStateMapping.AccessMask,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.buffer = destination.Native.Buffer,
		.offset = 0,
		.size = sizeInBytes
	};

	const VkDependencyInfo dependency{.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .pNext = nullptr, .bufferMemoryBarrierCount = 1, .pBufferMemoryBarriers = &barrier};
	vkCmdPipelineBarrier2(commandBuffer, &dependency);
}

void VulkanUploadService::RecordTextureUpload(
	VulkanRenderCommandList& commandList,
	const VulkanGpuAllocationRecord& destination,
	const VulkanGpuAllocationRecord& stagingResource,
	const RhiTextureUploadDesc& textureUpload,
	std::span<const VkBufferImageCopy> copyRegions,
	ResourceState finalState) noexcept
{
	const VkCommandBuffer commandBuffer = commandList.GetVulkanCommandBuffer();

	const VkImageSubresourceRange subresourceRange{
		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.baseMipLevel = 0,
		.levelCount = textureUpload.MipCount,
		.baseArrayLayer = 0,
		.layerCount = textureUpload.ArraySize
	};

	const VulkanResourceStateMapping transferDestination{
		.StageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
		.AccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
		.ImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
	};
	RecordVulkanImageTransition(commandBuffer, destination.Native.Image, subresourceRange, {}, transferDestination);
	vkCmdCopyBufferToImage(commandBuffer,
	                       stagingResource.Native.Buffer,
	                       destination.Native.Image,
	                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
	                       static_cast<std::uint32_t>(copyRegions.size()),
	                       copyRegions.data());

	const ResourceState submittedFinalState = commandList.GetQueueType() == ERhiQueueType::Copy ? ResourceState::Common : finalState;
	const VulkanResourceStateMapping finalStateMapping = VulkanTypeConversions::ToResourceStateMapping(submittedFinalState);

	RecordVulkanImageTransition(commandBuffer, destination.Native.Image, subresourceRange, transferDestination, finalStateMapping);
}
