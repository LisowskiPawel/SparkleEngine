#include "Vulkan/Capture/VulkanTextureReadback.h"

#include "Capture/RhiCaptureFormat.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Commands/VulkanImageTransition.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <utility>

VulkanTextureReadback::VulkanTextureReadback(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator) noexcept :
	m_rhi(rhi),
	m_memoryAllocator(memoryAllocator)
{
}

static void RecordTransition(VkCommandBuffer commandBuffer, VkImage image, ResourceState before, ResourceState after) noexcept
{
	if (before == after)
	{
		return;
	}

	const VulkanResourceStateMapping source = VulkanTypeConversions::ToResourceStateMapping(before);
	const VulkanResourceStateMapping destination = VulkanTypeConversions::ToResourceStateMapping(after);

	const VkImageSubresourceRange range{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1};
	RecordVulkanImageTransition(commandBuffer, image, range, source, destination);
}

VulkanTextureReadback::PendingReadback::~PendingReadback() noexcept
{
	if (Submission.IsValid())
	{
		DeviceOwner->GetCommandQueue(ERhiQueueType::Graphics).WaitForSubmission(Submission.Value);
	}
	if (Buffer != nullptr)
	{
		MemoryAllocator->QueueDestroyResource(std::move(Buffer));
	}

	if (CommandPool != VK_NULL_HANDLE)
	{
		vkDestroyCommandPool(DeviceOwner->GetDevice(), CommandPool, nullptr);
	}
}

std::unique_ptr<RhiTextureReadback> VulkanTextureReadback::BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept
{
	const bool bHasExtent = request.Width != 0 && request.Height != 0;
	const bool bCanRead = request.Resource && IsRhiCaptureFormatSupported(request.SourceFormat);
	const auto pitch = std::uint64_t{request.Width} * PixelFormatBytesPerTexel(request.SourceFormat);
	const bool bValidExtent = bHasExtent && std::in_range<std::uint32_t>(pitch);
	if (!bValidExtent || !bCanRead)
	{
		return {};
	}

	auto pending = std::make_unique<PendingReadback>();
	pending->MemoryAllocator = &m_memoryAllocator;
	pending->Output = {.Result = {.FrameId = request.FrameId}, .Width = request.Width, .Height = request.Height, .RowPitch = static_cast<std::uint32_t>(pitch), .Format = request.SourceFormat};
	pending->DeviceOwner = &m_rhi;
	const auto byteCount = pitch * request.Height;
	const VkBufferCreateInfo bufferInfo{.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = byteCount, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT, .sharingMode = VK_SHARING_MODE_EXCLUSIVE};
	pending->Buffer = m_memoryAllocator.CreateBuffer(bufferInfo, RhiMemoryCategory::Readback, RhiMemoryResidencyClass::HostReadback, L"Texture capture readback");
	if (!pending->Buffer || !RecordReadbackCopy(*pending, request) || !SubmitReadback(*pending, request.Resource))
	{
		return {};
	}
	return pending;
}

bool VulkanTextureReadback::RecordReadbackCopy(PendingReadback& pending, const RhiTextureCaptureRequest& request) noexcept
{
	const VkDevice device = m_rhi.GetDevice();
	const VkCommandPoolCreateInfo poolInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, .queueFamilyIndex = m_rhi.GetGraphicsQueueFamilyIndex()};
	if (vkCreateCommandPool(device, &poolInfo, nullptr, &pending.CommandPool) != VK_SUCCESS)
	{
		return false;
	}

	const VkCommandBufferAllocateInfo commandBufferInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = pending.CommandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1
	};

	if (vkAllocateCommandBuffers(device, &commandBufferInfo, &pending.CommandBuffer) != VK_SUCCESS)
	{
		return false;
	}

	const VkCommandBufferBeginInfo beginInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
	if (vkBeginCommandBuffer(pending.CommandBuffer, &beginInfo) != VK_SUCCESS)
	{
		return false;
	}

	const VkImage sourceImage = static_cast<VkImage>(request.Resource.Value);
	RecordTransition(pending.CommandBuffer, sourceImage, request.SourceState, ResourceState::CopySource);

	const VkBufferImageCopy copyRegion{
		.imageSubresource = VkImageSubresourceLayers{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
		.imageExtent = VkExtent3D{.width = request.Width, .height = request.Height, .depth = 1}
	};

	vkCmdCopyImageToBuffer(pending.CommandBuffer, sourceImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, pending.Buffer->Native.Buffer, 1, &copyRegion);
	RecordTransition(pending.CommandBuffer, sourceImage, ResourceState::CopySource, request.SourceState);
	return vkEndCommandBuffer(pending.CommandBuffer) == VK_SUCCESS;
}

bool VulkanTextureReadback::SubmitReadback(PendingReadback& pending, RhiResourceHandle source) noexcept
{
	auto* sourceLifetime = m_memoryAllocator.RetainRecordingResource(source);
	if (sourceLifetime == nullptr)
	{
		sourceLifetime = m_memoryAllocator.RetainCoordinatorRecordingResource(source);
	}

	const VkCommandBufferSubmitInfo commandBuffer{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = pending.CommandBuffer};
	const VulkanQueueSubmission submission{.CommandBuffers = std::span(&commandBuffer, 1)};
	pending.Submission = m_rhi.GetCommandQueue(ERhiQueueType::Graphics).Submit(submission);
	if (sourceLifetime != nullptr)
	{
		sourceLifetime->Release(pending.Submission);
	}
	return pending.Submission.IsValid();
}

RhiCaptureReadback VulkanTextureReadback::PendingReadback::ReadPixels() noexcept
{
	auto& readback = Output;
	readback.Pixels.resize(static_cast<std::size_t>(readback.RowPitch) * readback.Height);
	const bool bPixelsRead = MemoryAllocator->ReadAllocation(*Buffer, readback.Pixels.data(), readback.Pixels.size());
	if (!bPixelsRead)
	{
		return {.Result = {.FrameId = readback.Result.FrameId, .FailureReason = "Vulkan texture readback memory could not be copied to the CPU"}};
	}
	readback.Result.bSucceeded = true;
	return std::move(readback);
}

bool VulkanTextureReadback::PendingReadback::TryTake(RhiCaptureReadback& readback) noexcept
{
	if (!Submission.IsValid() || !DeviceOwner->GetCommandQueue(ERhiQueueType::Graphics).IsSubmissionComplete(Submission.Value))
	{
		return false;
	}
	readback = ReadPixels();
	Submission = {};
	return true;
}
