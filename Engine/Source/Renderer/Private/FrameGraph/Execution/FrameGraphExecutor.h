#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Execution/FrameGraphPassRecorder.h"

#include <vector>

class FrameGraph;
class RhiCommandList;
class RhiCommandListExecutor;

namespace enki
{
	class TaskScheduler;
}

class FrameGraphExecutor final
{
public:
	FrameGraphExecutor(const FrameGraph& frameGraph, const FrameGraphPlan& plan, RhiCommandListExecutor& submissionService, enki::TaskScheduler* frameScheduler);

	RhiCommandList& Execute(RhiCommandList& initialGraphicsCommandList);

private:
	RhiSubmissionState ResolveBatchWaits(const FrameGraphSubmissionBatch& batch) const noexcept;
	void ExecuteBatch(const FrameGraphSubmissionBatch& batch);

	const FrameGraphPlan& m_plan;
	RhiCommandListExecutor& m_submissionService;
	FrameGraphPassRecorder m_recordingExecutor;
	std::vector<RhiSubmissionToken> m_batchTokens;
	RhiSubmissionToken m_initializationToken{};
	bool m_bInitialGraphicsListAvailable = true;
};
