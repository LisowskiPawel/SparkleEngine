#include "PCH.h"

#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include <algorithm>
#include <cassert>

void FrameGraphCompiler::AssignPassQueues() noexcept
{
	for (FrameGraphPassNode& passRecord : m_plan.passes)
	{
		if (passRecord.bWritesBackBuffer || !m_queueCapabilities.SupportsIndependent(passRecord.queue))
		{
			passRecord.queue = ERhiQueueType::Graphics;
		}
	}
}

void FrameGraphCompiler::AddSynchronizationDependency(FrameGraphPassNode& passRecord, FrameGraphPassIndex dependency) noexcept
{
	if (std::ranges::find(passRecord.dependsOn, dependency) == passRecord.dependsOn.end())
	{
		passRecord.dependsOn.push_back(dependency);
	}
}

void FrameGraphCompiler::BuildSubmissionBatches() noexcept
{
	std::vector<FrameGraphSubmissionBatchIndex> passToBatch(m_plan.passes.size(), INVALID_FRAME_GRAPH_SUBMISSION_BATCH_INDEX);

	for (const FrameGraphPassIndex passIndex : m_plan.executionOrder)
	{
		FrameGraphPassNode& passRecord = m_plan.passes[passIndex];
		for (const FrameGraphAliasingBarrier& aliasingBarrier : passRecord.transientAliasingBarriers)
		{
			AddSynchronizationDependency(passRecord, aliasingBarrier.executeBeforePass);
		}

		std::array<std::optional<FrameGraphSubmissionBatchIndex>, RhiQueueTypeCount> waits{};
		for (const FrameGraphPassIndex dependencyPass : passRecord.dependsOn)
		{
			assert(dependencyPass < passToBatch.size());
			const FrameGraphSubmissionBatchIndex dependencyBatch = passToBatch[dependencyPass];
			assert(dependencyBatch != INVALID_FRAME_GRAPH_SUBMISSION_BATCH_INDEX);
			const ERhiQueueType producerQueue = m_plan.submissionBatches[dependencyBatch].queue;
			if (producerQueue != passRecord.queue)
			{
				// Completion on a queue covers all of its earlier submissions.
				auto& latest = waits[RhiQueueTypeToIndex(producerQueue)];
				latest = (std::max)(latest, std::optional{dependencyBatch});
			}
		}

		const bool bCanExtendBatch = !m_plan.submissionBatches.empty() && m_plan.submissionBatches.back().queue == passRecord.queue;
		const bool bWaitsCovered = bCanExtendBatch && std::ranges::equal(waits, m_plan.submissionBatches.back().waitForBatches, std::ranges::less_equal{});
		if (!bWaitsCovered)
		{
			const auto batchIndex = static_cast<FrameGraphSubmissionBatchIndex>(m_plan.submissionBatches.size());
			m_plan.submissionBatches.push_back(FrameGraphSubmissionBatch{.index = batchIndex, .queue = passRecord.queue, .waitForBatches = waits});
		}

		FrameGraphSubmissionBatch& batch = m_plan.submissionBatches.back();
		batch.passes.push_back(passIndex);
		passToBatch[passIndex] = batch.index;
	}
}
