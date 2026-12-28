// One Vulkan queue with the timeline semaphore that numbers its submissions.

#pragma once

#include "Commands/CommandQueue.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <span>

class VulkanDevice;

class VulkanCommandQueue final : public CommandQueue
{
public:
	VulkanCommandQueue(VulkanDevice& device, RhiQueueType queueType, VkQueue nativeQueue) noexcept;
	~VulkanCommandQueue() noexcept override;

	// The binary semaphores of a swap chain, which order the next submission after its acquire and before its present.
	void WaitInNextSubmission(VkSemaphore semaphore) noexcept;
	void SignalInNextSubmission(VkSemaphore semaphore) noexcept;
	VkResult Present(const VkPresentInfoKHR& presentInfo) noexcept;
	void WaitForIdle() noexcept override;
	std::uint64_t GetCompletedSubmissionValue() const noexcept override;

	VkQueue GetNativeQueue() const noexcept;

	VkSemaphore GetTimelineSemaphore() const noexcept { return m_timelineSemaphore; }

private:
	void SubmitNative(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits, std::uint64_t submissionValue) noexcept override;
	void WaitForNativeSubmission(std::uint64_t submissionValue) noexcept override;

	VulkanDevice& m_device;
	VkQueue m_nativeQueue;
	VkSemaphore m_timelineSemaphore = VK_NULL_HANDLE;
	VkSemaphore m_nextWaitSemaphore = VK_NULL_HANDLE;
	VkSemaphore m_nextSignalSemaphore = VK_NULL_HANDLE;
};
