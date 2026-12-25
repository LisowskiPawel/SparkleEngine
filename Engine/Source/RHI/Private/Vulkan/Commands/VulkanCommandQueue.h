#pragma once

#include "RHI/Public/Commands/RhiQueue.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <span>

class VulkanDevice;

namespace spdlog
{
	class logger;
}

struct VulkanQueueSubmission final
{
	std::span<const VkCommandBufferSubmitInfo> CommandBuffers;
	RhiSubmissionState Waits;
	VkSemaphore BinaryWaitSemaphore = VK_NULL_HANDLE;
	VkSemaphore BinarySignalSemaphore = VK_NULL_HANDLE;
};

class VulkanCommandQueue final
{
public:
	VulkanCommandQueue(VulkanDevice& device, RhiQueueType queueType, VkQueue nativeQueue) noexcept;
	~VulkanCommandQueue() noexcept;

	VulkanCommandQueue(const VulkanCommandQueue&) = delete;
	VulkanCommandQueue& operator=(const VulkanCommandQueue&) = delete;
	VulkanCommandQueue(VulkanCommandQueue&&) = delete;
	VulkanCommandQueue& operator=(VulkanCommandQueue&&) = delete;

	RhiSubmissionToken Submit(const VulkanQueueSubmission& submission) noexcept;
	VkResult Present(const VkPresentInfoKHR& presentInfo) noexcept;
	void DrainForSwapChainRecreation() noexcept;
	void WaitForSubmission(std::uint64_t submissionValue) noexcept;
	bool HasSubmitted(std::uint64_t submissionValue) const noexcept;
	bool IsSubmissionComplete(std::uint64_t submissionValue) const noexcept;

	RhiSubmissionToken GetLastSubmittedToken() const noexcept;
	std::uint64_t GetCompletedSubmissionValue() const noexcept;

	VkQueue GetNativeQueue() const noexcept;
	VkSemaphore GetTimelineSemaphore() const noexcept;

private:
	static std::uint64_t GetWaitTimeoutNanoseconds() noexcept;

	Threading::OwnerThread m_owner{"Vulkan command queue"};
	VulkanDevice& m_device;
	RhiQueueType m_queueType = RhiQueueType::Graphics;
	VkQueue m_nativeQueue;
	VkSemaphore m_timelineSemaphore = VK_NULL_HANDLE;
	std::uint64_t m_lastSubmittedValue = 0;
};
