// One Vulkan queue with the timeline semaphore that numbers its submissions.

#include "Vulkan/Commands/VulkanCommandQueue.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"

#include <format>
#include <utility>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogVulkanCommandQueue, "RHI.Vulkan.Queue");

static VkSemaphoreSubmitInfo SemaphoreSubmission(VkSemaphore semaphore, std::uint64_t value = 0) noexcept
{
	VkSemaphoreSubmitInfo semaphoreSubmission = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO, .semaphore = semaphore, .value = value, .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT};
	return semaphoreSubmission;
}

#if SPARKLE_BUILD_SHIPPING
static constexpr std::uint64_t GpuWaitTimeoutNanoseconds = UINT64_MAX;
#else
static constexpr std::uint64_t GpuWaitTimeoutNanoseconds = 30'000'000'000ull;
#endif

VulkanCommandQueue::VulkanCommandQueue(VulkanDevice& device, RhiQueueType queueType, VkQueue nativeQueue) noexcept :
	CommandQueue(queueType),
	m_device(device),
	m_nativeQueue(nativeQueue)
{
	const VkSemaphoreTypeCreateInfo timelineCreateInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO, .pNext = nullptr, .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE, .initialValue = 0};
	const VkSemaphoreCreateInfo semaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, .pNext = &timelineCreateInfo, .flags = 0};
	const auto nativeDevice = device.GetNativeDevice();
	const VkResult result = vkCreateSemaphore(nativeDevice, &semaphoreInfo, nullptr, &m_timelineSemaphore);
	VulkanResult::RequireSuccess(result, "vkCreateSemaphore(timeline)", LogVulkanCommandQueue);
}

VulkanCommandQueue::~VulkanCommandQueue() noexcept
{
	AssertOwner();
	const auto nativeDevice = m_device.GetNativeDevice();
	vkDestroySemaphore(nativeDevice, m_timelineSemaphore, nullptr);
}

void VulkanCommandQueue::WaitInNextSubmission(VkSemaphore semaphore) noexcept
{
	AssertOwner();
	m_nextWaitSemaphore = semaphore;
}

void VulkanCommandQueue::SignalInNextSubmission(VkSemaphore semaphore) noexcept
{
	AssertOwner();
	m_nextSignalSemaphore = semaphore;
}

void VulkanCommandQueue::SubmitNative(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits, std::uint64_t submissionValue) noexcept
{
	std::vector<VkCommandBufferSubmitInfo> commandBuffers;
	const auto commandListCount = commandLists.size();
	commandBuffers.reserve(commandListCount);
	for (const NativeGraphicsCommandListHandle commandList : commandLists)
	{
		commandBuffers.push_back({.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = static_cast<VkCommandBuffer>(commandList.Value)});
	}

	std::vector<VkSemaphoreSubmitInfo> nativeWaits;
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto producerType = static_cast<RhiQueueType>(queueIndex);
		const RhiSubmissionToken token = waits.GetToken(producerType);
		const bool bCrossQueueWait = token.IsValid() && producerType != GetQueueType();
		if (bCrossQueueWait)
		{
			const VkSemaphore producerTimeline = m_device.GetCommandQueue(producerType).m_timelineSemaphore;
			const auto submission = SemaphoreSubmission(producerTimeline, token.Value);
			nativeWaits.push_back(submission);
		}
	}

	std::vector<VkSemaphoreSubmitInfo> nativeSignals{SemaphoreSubmission(m_timelineSemaphore, submissionValue)};
	{
		const VkSemaphore semaphore = std::exchange(m_nextWaitSemaphore, VK_NULL_HANDLE);
		const bool bHasSemaphore = static_cast<bool>(semaphore);
		if (bHasSemaphore)
		{
			const auto submission = SemaphoreSubmission(semaphore);
			nativeWaits.push_back(submission);
		}
	}

	{
		const VkSemaphore semaphore = std::exchange(m_nextSignalSemaphore, VK_NULL_HANDLE);
		const bool bSemaphorePresent = static_cast<bool>(semaphore);
		if (bSemaphorePresent)
		{
			const auto submission = SemaphoreSubmission(semaphore);
			nativeSignals.push_back(submission);
		}
	}

	const VkSubmitInfo2 submitInfo{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.waitSemaphoreInfoCount = static_cast<std::uint32_t>(nativeWaits.size()),
		.pWaitSemaphoreInfos = nativeWaits.data(),
		.commandBufferInfoCount = static_cast<std::uint32_t>(commandBuffers.size()),
		.pCommandBufferInfos = commandBuffers.data(),
		.signalSemaphoreInfoCount = static_cast<std::uint32_t>(nativeSignals.size()),
		.pSignalSemaphoreInfos = nativeSignals.data()};
	const VkResult result = vkQueueSubmit2(m_nativeQueue, 1, &submitInfo, VK_NULL_HANDLE);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto lossQueue = GetQueueType();
	VulkanGpuCrash::ObserveLoss(m_device, lossQueue, result);
#endif

	VulkanResult::RequireSuccess(result, "vkQueueSubmit2", LogVulkanCommandQueue);
}

VkResult VulkanCommandQueue::Present(const VkPresentInfoKHR& presentInfo) noexcept
{
	AssertOwner();
	const VkResult result = m_device.GetQueuePresent()(m_nativeQueue, &presentInfo);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto lossQueue = GetQueueType();
	VulkanGpuCrash::ObserveLoss(m_device, lossQueue, result);
#endif

	return result;
}

void VulkanCommandQueue::WaitForIdle() noexcept
{
	AssertOwner();
	const VkResult result = vkQueueWaitIdle(m_nativeQueue);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto lossQueue = GetQueueType();
	VulkanGpuCrash::ObserveLoss(m_device, lossQueue, result);
#endif

	VulkanResult::RequireSuccess(result, "vkQueueWaitIdle", LogVulkanCommandQueue);
}

void VulkanCommandQueue::WaitForNativeSubmission(std::uint64_t submissionValue) noexcept
{
	const VkSemaphoreWaitInfo
		waitInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO, .pNext = nullptr, .flags = 0, .semaphoreCount = 1, .pSemaphores = &m_timelineSemaphore, .pValues = &submissionValue};

	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkWaitSemaphores(nativeDevice, &waitInfo, GpuWaitTimeoutNanoseconds);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto lossQueue = GetQueueType();
	VulkanGpuCrash::ObserveLoss(m_device, lossQueue, result);
#endif

	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		const std::string nativeFailure = VulkanResult::FormatFailure("vkWaitSemaphores", result);
		const auto queueType = GetQueueType();
		const auto failureMessage = std::format("{} while waiting for Vulkan {} queue submission {}.", nativeFailure, static_cast<std::uint32_t>(queueType), submissionValue);
		Diagnostics::Fatal(LogVulkanCommandQueue, __FILE__, __LINE__, failureMessage);
	}
}

std::uint64_t VulkanCommandQueue::GetCompletedSubmissionValue() const noexcept
{
	AssertOwner();
	std::uint64_t completedValue = 0;
	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkGetSemaphoreCounterValue(nativeDevice, m_timelineSemaphore, &completedValue);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto lossQueue = GetQueueType();
	VulkanGpuCrash::ObserveLoss(m_device, lossQueue, result);
#endif

	VulkanResult::RequireSuccess(result, "vkGetSemaphoreCounterValue", LogVulkanCommandQueue);
	return completedValue;
}

VkQueue VulkanCommandQueue::GetNativeQueue() const noexcept
{
	AssertOwner();
	return m_nativeQueue;
}
