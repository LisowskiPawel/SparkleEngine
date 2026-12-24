#include "FrameGraph/Execution/FrameGraphSubmissionExecutor.h"

#include "RHI/Public/Commands/RhiCommandSubmissionService.h"

#include <algorithm>
#include <utility>

FrameGraphSubmissionExecutor::FrameGraphSubmissionExecutor(
	const FrameGraph& frameGraph,
	const FrameGraphPlan& plan,
	RhiCommandSubmissionService& submissionService,
	enki::TaskScheduler* frameScheduler) :
	m_plan(plan),
	m_submissionService(submissionService),
	m_recordingExecutor(frameGraph, plan, submissionService, frameScheduler),
	m_batchTokens(plan.submissionBatches.size())
{
}

RenderCommandList& FrameGraphSubmissionExecutor::Execute(RenderCommandList& initialGraphicsCommandList)
{
	// Other queues wait for the frame-begin barriers, so those must be submitted first.
	if (std::ranges::any_of(m_plan.submissionBatches, [](const FrameGraphSubmissionBatch& batch) { return batch.queue != ERhiQueueType::Graphics; }))
	{
		m_initializationToken = m_submissionService.SubmitCurrentGraphicsCommandList();
		m_bInitialGraphicsListAvailable = false;
	}

	for (const FrameGraphSubmissionBatch& batch : m_plan.submissionBatches)
	{
		ExecuteBatch(batch);
	}

	if (m_bInitialGraphicsListAvailable)
	{
		return initialGraphicsCommandList;
	}

	return m_submissionService.BeginCurrentGraphicsCommandList();
}

RhiSubmissionState FrameGraphSubmissionExecutor::ResolveBatchWaits(const FrameGraphSubmissionBatch& batch) const noexcept
{
	RhiSubmissionState waits;
	for (const auto dependencyBatch : batch.waitForBatches)
	{
		if (dependencyBatch)
		{
			waits.MarkUsed(m_batchTokens[*dependencyBatch]);
		}
	}

	if (batch.queue != ERhiQueueType::Graphics)
	{
		waits.MarkUsed(m_initializationToken);
	}

	return waits;
}

void FrameGraphSubmissionExecutor::ExecuteBatch(const FrameGraphSubmissionBatch& batch)
{
	const auto waits = ResolveBatchWaits(batch);
	const bool bUsesCurrentGraphics = batch.queue == ERhiQueueType::Graphics && m_bInitialGraphicsListAvailable;
	RhiCommandRecordingLease initializationLease;
	if (bUsesCurrentGraphics)
	{
		initializationLease = m_submissionService.TakeCurrentGraphicsCommandRecordingLease();
		m_bInitialGraphicsListAvailable = false;
	}

	const auto recordings = m_recordingExecutor.RecordBatch(batch, std::move(initializationLease));
	m_batchTokens[batch.index] = m_submissionService.SubmitCommandRecordingBatch(recordings, waits);
}
