#include "Vulkan/Commands/VulkanFrameSubmission.h"

#include "Commands/RhiCommandRecordingLeaseAccess.h"

#include "Vulkan/Commands/VulkanCommandRecordingContext.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/SwapChain/VulkanSwapChain.h"

#include <utility>

VulkanFrameSubmission::VulkanFrameSubmission(VulkanRhi& rhi, VulkanSwapChain& swapChain, VulkanCommandRecordingContext& commandContext, const std::uint32_t& frameIndex) noexcept :
	m_rhi(rhi),
	m_swapChain(swapChain),
	m_commandContext(commandContext),
	m_currentFrameIndex(frameIndex)
{
}

void VulkanFrameSubmission::BeginFrame() noexcept
{
	m_bHasConsumedAcquireSemaphore = false;
	m_pendingQueueWaits = {};
}

bool VulkanFrameSubmission::AcquireBackBuffer() noexcept
{
	m_bHasAcquiredBackBuffer = m_swapChain.AcquireNextImage(m_currentFrameIndex);
	return m_bHasAcquiredBackBuffer;
}

void VulkanFrameSubmission::ResetPresentation() noexcept
{
	m_bHasAcquiredBackBuffer = false;
	m_bHasConsumedAcquireSemaphore = false;
}

RhiSubmissionToken VulkanFrameSubmission::SubmitBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& dependencies) noexcept
{
	const auto queue = RhiCommandRecordingLeaseAccess::AdmitBatch(leases, &m_commandContext, CommandSlotsPerFrameQueue);
	if (!queue)
	{
		return {};
	}

	const auto waits = ConsumeQueueWaits(*queue, dependencies);
	const auto acquireSemaphore = ConsumeAcquireSemaphore(*queue);
	return m_commandContext.SubmitBatch(*queue, leases, waits, acquireSemaphore);
}

RhiSubmissionState VulkanFrameSubmission::ConsumeQueueWaits(ERhiQueueType queueType, const RhiSubmissionState& dependencies) noexcept
{
	const std::size_t queueIndex = RhiQueueTypeToIndex(queueType);
	auto resolvedWaits = std::exchange(m_pendingQueueWaits[queueIndex], {});
	for (std::size_t producerIndex = 0; producerIndex < RhiQueueTypeCount; ++producerIndex)
	{
		resolvedWaits.MarkUsed(dependencies.GetToken(static_cast<ERhiQueueType>(producerIndex)));
	}

	return resolvedWaits;
}

VkSemaphore VulkanFrameSubmission::ConsumeAcquireSemaphore(ERhiQueueType queueType) noexcept
{
	if (queueType == ERhiQueueType::Graphics && m_bHasAcquiredBackBuffer && !m_bHasConsumedAcquireSemaphore)
	{
		m_bHasConsumedAcquireSemaphore = true;
		return m_swapChain.GetImageAvailableSemaphore(m_currentFrameIndex);
	}

	return VK_NULL_HANDLE;
}

void VulkanFrameSubmission::QueueWait(ERhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept
{
	if (!IsRhiQueueTypeValid(waitQueue) || !executionToken.IsValid() || waitQueue == executionToken.Queue)
	{
		return;
	}
	m_pendingQueueWaits[RhiQueueTypeToIndex(waitQueue)].MarkUsed(executionToken);
}

bool VulkanFrameSubmission::IsSubmissionComplete(RhiSubmissionToken token) const noexcept
{
	return !token.IsValid() || m_rhi.GetCommandQueue(token.Queue).IsSubmissionComplete(token.Value);
}

RhiSubmissionToken VulkanFrameSubmission::GetLastSubmittedToken(ERhiQueueType queueType) const noexcept
{
	return IsRhiQueueTypeValid(queueType) ? m_rhi.GetCommandQueue(queueType).GetLastSubmittedToken() : RhiSubmissionToken{};
}

void VulkanFrameSubmission::DrainForSwapChainRecreation() noexcept
{
	VulkanCommandQueue& graphicsQueue = m_rhi.GetCommandQueue(ERhiQueueType::Graphics);
	const RhiSubmissionToken lastSubmission = graphicsQueue.GetLastSubmittedToken();
	if (lastSubmission.IsValid())
	{
		graphicsQueue.WaitForSubmission(lastSubmission.Value);
	}

	graphicsQueue.DrainForSwapChainRecreation();
}

RhiSubmissionState VulkanFrameSubmission::ConsumePresentationWaits() noexcept
{
	auto& pendingWaits = m_pendingQueueWaits[RhiQueueTypeToIndex(ERhiQueueType::Graphics)];
	auto waits = std::exchange(pendingWaits, {});
	for (const ERhiQueueType queueType : {ERhiQueueType::Compute, ERhiQueueType::Copy})
	{
		waits.MarkUsed(m_rhi.GetCommandQueue(queueType).GetLastSubmittedToken());
	}

	return waits;
}

bool VulkanFrameSubmission::SubmitAndPresent(RhiCommandRecordingLease lease) noexcept
{
	if (!lease.IsValid())
	{
		ResetPresentation();
		return false;
	}

	const VkSemaphore renderFinishedSemaphore = m_swapChain.GetCurrentRenderFinishedSemaphore();
	const auto waits = ConsumePresentationWaits();
	const auto acquireSemaphore = ConsumeAcquireSemaphore(ERhiQueueType::Graphics);

	const RhiSubmissionToken frameToken = m_commandContext.SubmitBatch(
		ERhiQueueType::Graphics,
		std::span(&lease, 1),
		waits,
		acquireSemaphore,
		renderFinishedSemaphore);

	return CompletePresentation(frameToken, renderFinishedSemaphore);
}

bool VulkanFrameSubmission::CompletePresentation(RhiSubmissionToken frameToken, VkSemaphore renderFinishedSemaphore) noexcept
{
	if (!frameToken.IsValid())
	{
		m_bHasAcquiredBackBuffer = false;
		return false;
	}

	const bool bResizeRequired = m_swapChain.Present(renderFinishedSemaphore);
	if (bResizeRequired)
	{
		(void) m_swapChain.ConsumeResizeRequest();
	}
	ResetPresentation();
	return bResizeRequired;
}
