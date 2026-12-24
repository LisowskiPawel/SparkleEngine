#pragma once

#include "Commands/CommandRecordingContext.h"
#include "Vulkan/VulkanIncludes.h"

class VulkanDescriptorAllocator;
class VulkanDescriptorService;
class VulkanGpuMemoryAllocator;
class VulkanRhi;

class VulkanCommandRecordingContext final : public CommandRecordingContext
{
public:
	VulkanCommandRecordingContext(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, VulkanDescriptorService& descriptorService, std::uint32_t maximumFramesInFlight) noexcept;
	~VulkanCommandRecordingContext() noexcept override;

	RhiSubmissionToken SubmitBatch(
		ERhiQueueType queueType,
		std::span<RhiCommandRecordingLease> leases,
		const RhiSubmissionState& waits = {},
		VkSemaphore binaryWaitSemaphore = VK_NULL_HANDLE,
		VkSemaphore binarySignalSemaphore = VK_NULL_HANDLE) noexcept;

private:
	void WaitForSubmission(RhiSubmissionToken token) noexcept override;

	VulkanRhi& m_rhi;
};
