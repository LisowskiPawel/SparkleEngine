#pragma once

#include "Commands/CommandRecordingContext.h"
#include "Vulkan/VulkanIncludes.h"

class VulkanDescriptorTableRegistry;
class VulkanDescriptorService;
class VulkanGpuMemoryAllocator;
class VulkanDevice;

class VulkanCommandRecordingContext final : public CommandRecordingContext
{
public:
	VulkanCommandRecordingContext(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, VulkanDescriptorService& descriptorService, std::uint32_t maximumFramesInFlight) noexcept;
	~VulkanCommandRecordingContext() noexcept override;

	RhiSubmissionToken SubmitBatch(
		RhiQueueType queueType,
		std::span<RhiCommandRecordingLease> leases,
		const RhiSubmissionState& waits = {},
		VkSemaphore binaryWaitSemaphore = VK_NULL_HANDLE,
		VkSemaphore binarySignalSemaphore = VK_NULL_HANDLE) noexcept;

private:
	void WaitForSubmission(RhiSubmissionToken token) noexcept override;

	VulkanDevice& m_device;
};
