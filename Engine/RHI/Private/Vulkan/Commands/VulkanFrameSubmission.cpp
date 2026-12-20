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
	for (RhiSubmissionState& waits : m_pendingQueueWaits)
	{
		waits.Clear();
	}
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

RhiSubmissionToken VulkanFrameSubmission::SubmitBatch(std::span<RhiCommandRecordingLease> leases, std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	const auto queue = RhiCommandRecordingLeaseAccess::AdmitBatch(leases, &m_commandContext, VulkanCommandRecordingContext::MaximumContextsPerFrameQueue);
	if (!queue)
	{
		return {};
	}

	const auto waits = ResolveSubmissionWaits(*queue, ConsumeQueueWaits(*queue, waitTokens));
	return m_commandContext.SubmitBatch(*queue, leases, waits.GetTokens(), waits.AcquireSemaphore);
}

VulkanFrameSubmission::SubmissionWaits VulkanFrameSubmission::ResolveSubmissionWaits(ERhiQueueType queueType, const RhiSubmissionState& state) noexcept
{
	SubmissionWaits waits;
	waits.TokenCount = state.CopyTokens(waits.Tokens);
	waits.AcquireSemaphore = ConsumeAcquireSemaphore(queueType);
	return waits;
}

RhiSubmissionState VulkanFrameSubmission::ConsumeQueueWaits(ERhiQueueType queueType, std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	const std::size_t queueIndex = RhiQueueTypeToIndex(queueType);
	RhiSubmissionState resolvedWaits = m_pendingQueueWaits[queueIndex];
	for (const RhiSubmissionToken waitToken : waitTokens)
	{
		resolvedWaits.MarkUsed(waitToken);
	}

	m_pendingQueueWaits[queueIndex].Clear();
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
	RhiSubmissionState waits = m_pendingQueueWaits[RhiQueueTypeToIndex(ERhiQueueType::Graphics)];
	m_pendingQueueWaits[RhiQueueTypeToIndex(ERhiQueueType::Graphics)].Clear();
	for (const ERhiQueueType queueType : {ERhiQueueType::Compute, ERhiQueueType::Copy})
	{
		waits.MarkUsed(m_rhi.GetCommandQueue(queueType).GetLastSubmittedToken());
	}

	return waits;
}

RhiSubmissionToken VulkanFrameSubmission::SubmitCurrentGraphicsCommandList(std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	auto lease = m_commandContext.TakeCurrentGraphicsCommandRecordingLease(m_currentFrameIndex);
	return SubmitBatch(std::span(&lease, 1), waitTokens);
}

bool VulkanFrameSubmission::SubmitAndPresent() noexcept
{
	auto lease = m_commandContext.TakeCurrentGraphicsCommandRecordingLease(m_currentFrameIndex);
	if (!lease.IsValid())
	{
		ResetPresentation();
		return false;
	}

	const VkSemaphore renderFinishedSemaphore = m_swapChain.GetCurrentRenderFinishedSemaphore();
	const auto waits = ResolveSubmissionWaits(ERhiQueueType::Graphics, ConsumePresentationWaits());

	const RhiSubmissionToken frameToken = m_commandContext.SubmitBatch(
		ERhiQueueType::Graphics,
		std::span(&lease, 1),
		waits.GetTokens(),
		waits.AcquireSemaphore,
		VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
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
