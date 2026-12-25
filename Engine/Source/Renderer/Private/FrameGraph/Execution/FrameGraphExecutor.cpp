#include "FrameGraph/Execution/FrameGraphExecutor.h"

#include "RHI/Public/Commands/RhiCommandListExecutor.h"

#include <algorithm>
#include <utility>

FrameGraphExecutor::FrameGraphExecutor(
	const FrameGraph& frameGraph,
	const FrameGraphPlan& plan,
	RhiCommandListExecutor& submissionService,
	enki::TaskScheduler* frameScheduler) :
	m_plan(plan),
	m_submissionService(submissionService),
	m_recordingExecutor(frameGraph, plan, submissionService, frameScheduler),
	m_batchTokens(plan.submissionBatches.size())
{
}

RhiCommandList& FrameGraphExecutor::Execute(RhiCommandList& initialGraphicsCommandList)
{
	// Other queues wait for the frame-begin barriers, so those must be submitted first.
	if (std::ranges::any_of(m_plan.submissionBatches, [](const FrameGraphSubmissionBatch& batch) { return batch.queue != RhiQueueType::Graphics; }))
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

RhiSubmissionState FrameGraphExecutor::ResolveBatchWaits(const FrameGraphSubmissionBatch& batch) const noexcept
{
	RhiSubmissionState waits;
	for (const auto dependencyBatch : batch.waitForBatches)
	{
		if (dependencyBatch)
		{
			waits.MarkUsed(m_batchTokens[*dependencyBatch]);
		}
	}

	if (batch.queue != RhiQueueType::Graphics)
	{
		waits.MarkUsed(m_initializationToken);
	}

	return waits;
}

void FrameGraphExecutor::ExecuteBatch(const FrameGraphSubmissionBatch& batch)
{
	const auto waits = ResolveBatchWaits(batch);
	const bool bUsesCurrentGraphics = batch.queue == RhiQueueType::Graphics && m_bInitialGraphicsListAvailable;
	RhiCommandRecordingLease initializationLease;
	if (bUsesCurrentGraphics)
	{
		initializationLease = m_submissionService.TakeCurrentGraphicsCommandRecordingLease();
		m_bInitialGraphicsListAvailable = false;
	}

	const auto recordings = m_recordingExecutor.RecordBatch(batch, std::move(initializationLease));
	m_batchTokens[batch.index] = m_submissionService.SubmitCommandRecordingBatch(recordings, waits);
}
