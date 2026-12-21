#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/Device/VulkanRhi.h"

#include <array>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogVulkanCommandQueue, "RHI.Vulkan.Queue");

static VkSemaphoreSubmitInfo SemaphoreSubmission(VkSemaphore semaphore, std::uint64_t value = 0) noexcept
{
	return {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
		.semaphore = semaphore,
		.value = value,
		.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT
	};
}

std::uint64_t VulkanCommandQueue::GetWaitTimeoutNanoseconds() noexcept
{
#if SPARKLE_BUILD_SHIPPING
	return UINT64_MAX;
#else
	return 30'000'000'000ull;
#endif
}

VulkanCommandQueue::VulkanCommandQueue(VulkanRhi& rhi, ERhiQueueType queueType, std::shared_ptr<VulkanNativeQueue> nativeQueue) noexcept :
    m_rhi(rhi),
    m_queueType(queueType),
    m_nativeQueue(std::move(nativeQueue))
{
	const VkSemaphoreTypeCreateInfo timelineCreateInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO, .pNext = nullptr, .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE, .initialValue = 0};
	const VkSemaphoreCreateInfo semaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, .pNext = &timelineCreateInfo, .flags = 0};
	const VkResult result = vkCreateSemaphore(rhi.GetDevice(), &semaphoreInfo, nullptr, &m_timelineSemaphore);
	VulkanResult::RequireSuccess(result, "vkCreateSemaphore(timeline)", LogVulkanCommandQueue);
}

VulkanCommandQueue::~VulkanCommandQueue() noexcept
{
	m_owner.AssertAccess();
	if (m_timelineSemaphore != VK_NULL_HANDLE)
	{
		vkDestroySemaphore(m_rhi.GetDevice(), m_timelineSemaphore, nullptr);
		m_timelineSemaphore = VK_NULL_HANDLE;
	}
}

RhiSubmissionToken VulkanCommandQueue::Submit(const VulkanQueueSubmission& submission) noexcept
{
	m_owner.AssertAccess();
	if (m_nativeQueue == nullptr || *m_nativeQueue == VK_NULL_HANDLE || submission.CommandBuffers.empty())
	{
		Diagnostics::Fatal(LogVulkanCommandQueue, __FILE__, __LINE__, "Submit called without a queue or command buffer");
		return {};
	}

	const RhiSubmissionState waitState = ResolveWaitState(submission.WaitTokens);
	std::array<VkSemaphoreSubmitInfo, RhiQueueTypeCount + 1> waits;
	std::uint32_t waitCount = 0;
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto queue = static_cast<ERhiQueueType>(queueIndex);
		const auto token = waitState.GetToken(queue);
		if (token.IsValid())
		{
			waits[waitCount++] = SemaphoreSubmission(m_rhi.GetCommandQueue(queue).GetTimelineSemaphore(), token.Value);
		}
	}
	if (submission.BinaryWaitSemaphore != VK_NULL_HANDLE)
	{
		waits[waitCount++] = SemaphoreSubmission(submission.BinaryWaitSemaphore);
	}

	const std::uint64_t submissionValue = m_nextSubmissionValue++;
	const std::array signals{
		SemaphoreSubmission(m_timelineSemaphore, submissionValue),
		SemaphoreSubmission(submission.BinarySignalSemaphore)
	};
	const VkSubmitInfo2 native{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.waitSemaphoreInfoCount = waitCount,
		.pWaitSemaphoreInfos = waits.data(),
		.commandBufferInfoCount = static_cast<std::uint32_t>(submission.CommandBuffers.size()),
		.pCommandBufferInfos = submission.CommandBuffers.data(),
		.signalSemaphoreInfoCount = submission.BinarySignalSemaphore != VK_NULL_HANDLE ? 2u : 1u,
		.pSignalSemaphoreInfos = signals.data()
	};
	const VkResult result = vkQueueSubmit2(*m_nativeQueue, 1, &native, VK_NULL_HANDLE);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (result == VK_ERROR_DEVICE_LOST)
	{
		VulkanGpuCrash::ObserveLoss(m_rhi, m_queueType, result);
	}
#endif
	VulkanResult::RequireSuccess(result, "vkQueueSubmit2", LogVulkanCommandQueue);

	m_lastSubmittedValue = submissionValue;
	return RhiSubmissionToken{.Queue = m_queueType, .Value = submissionValue};
}

RhiSubmissionState VulkanCommandQueue::ResolveWaitState(std::span<const RhiSubmissionToken> waitTokens) const noexcept
{
	RhiSubmissionState waitState;
	for (const RhiSubmissionToken token : waitTokens)
	{
		if (!token.IsValid() || token.Queue == m_queueType)
		{
			continue;
		}
		if (!m_rhi.GetCommandQueue(token.Queue).HasSubmitted(token.Value))
		{
			Diagnostics::Fatal(LogVulkanCommandQueue, __FILE__, __LINE__, "Submit rejected a wait for an unsubmitted queue value");
		}
		waitState.MarkUsed(token);
	}
	return waitState;
}

VkResult VulkanCommandQueue::Present(const VkPresentInfoKHR& presentInfo) noexcept
{
	m_owner.AssertAccess();
	if (m_nativeQueue == nullptr || *m_nativeQueue == VK_NULL_HANDLE)
	{
		return VK_ERROR_INITIALIZATION_FAILED;
	}

	const VkResult result = vkQueuePresentKHR(*m_nativeQueue, &presentInfo);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::ObserveLoss(m_rhi, m_queueType, result);
#endif
	return result;
}

void VulkanCommandQueue::DrainForSwapChainRecreation() noexcept
{
	m_owner.AssertAccess();
	if (m_nativeQueue == nullptr || *m_nativeQueue == VK_NULL_HANDLE)
	{
		return;
	}

	const VkResult result = vkQueueWaitIdle(*m_nativeQueue);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::ObserveLoss(m_rhi, m_queueType, result);
#endif

	VulkanResult::RequireSuccess(result, "vkQueueWaitIdle", LogVulkanCommandQueue);
}

void VulkanCommandQueue::WaitForSubmission(std::uint64_t submissionValue) noexcept
{
	m_owner.AssertAccess();
	if (submissionValue == 0)
	{
		return;
	}
	if (!HasSubmitted(submissionValue))
	{
		Diagnostics::Fatal(LogVulkanCommandQueue, __FILE__, __LINE__, "CPU wait rejected an unsubmitted value");
		return;
	}
	if (IsSubmissionComplete(submissionValue))
	{
		return;
	}

	const VkSemaphoreWaitInfo
	    waitInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO, .pNext = nullptr, .flags = 0, .semaphoreCount = 1, .pSemaphores = &m_timelineSemaphore, .pValues = &submissionValue};

	const VkResult result = vkWaitSemaphores(m_rhi.GetDevice(), &waitInfo, GetWaitTimeoutNanoseconds());
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::ObserveLoss(m_rhi, m_queueType, result);
#endif
	if (!VulkanResult::Succeeded(result))
	{
		const std::string nativeFailure = VulkanResult::FormatFailure("vkWaitSemaphores", result);
		const auto failureMessage = std::format("{} while waiting for Vulkan {} queue submission {}.", nativeFailure, static_cast<std::uint32_t>(m_queueType), submissionValue);
		Diagnostics::Fatal(LogVulkanCommandQueue, __FILE__, __LINE__, failureMessage);
	}
}

bool VulkanCommandQueue::HasSubmitted(std::uint64_t submissionValue) const noexcept
{
	m_owner.AssertAccess();
	if (m_nativeQueue == nullptr)
	{
		return false;
	}
	return submissionValue != 0 && submissionValue <= m_lastSubmittedValue;
}

bool VulkanCommandQueue::IsSubmissionComplete(std::uint64_t submissionValue) const noexcept
{
	m_owner.AssertAccess();
	return submissionValue == 0 || GetCompletedSubmissionValue() >= submissionValue;
}

RhiSubmissionToken VulkanCommandQueue::GetLastSubmittedToken() const noexcept
{
	m_owner.AssertAccess();
	if (m_nativeQueue == nullptr)
	{
		return {};
	}
	return RhiSubmissionToken{.Queue = m_queueType, .Value = m_lastSubmittedValue};
}

std::uint64_t VulkanCommandQueue::GetCompletedSubmissionValue() const noexcept
{
	m_owner.AssertAccess();
	std::uint64_t completedValue = 0;
	const VkResult result = vkGetSemaphoreCounterValue(m_rhi.GetDevice(), m_timelineSemaphore, &completedValue);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::ObserveLoss(m_rhi, m_queueType, result);
	if (result == VK_ERROR_DEVICE_LOST)
	{
		const auto failureMessage = VulkanResult::FormatFailure("vkGetSemaphoreCounterValue", result);
		Diagnostics::Fatal(LogVulkanCommandQueue, __FILE__, __LINE__, failureMessage);
	}
#endif
	return VulkanResult::Succeeded(result) ? completedValue : 0;
}

VkQueue VulkanCommandQueue::GetNativeQueue() const noexcept
{
	m_owner.AssertAccess();
	return m_nativeQueue != nullptr ? *m_nativeQueue : VK_NULL_HANDLE;
}

VkSemaphore VulkanCommandQueue::GetTimelineSemaphore() const noexcept
{
	m_owner.AssertAccess();
	return m_timelineSemaphore;
}
