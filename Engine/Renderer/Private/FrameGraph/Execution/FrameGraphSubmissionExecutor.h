#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Execution/FrameGraphRecordingExecutor.h"

#include <vector>

class FrameGraph;
class RenderCommandList;
class RhiCommandSubmissionService;

namespace enki
{
	class TaskScheduler;
}

class FrameGraphSubmissionExecutor final
{
public:
	FrameGraphSubmissionExecutor(const FrameGraph& frameGraph, const FrameGraphPlan& plan, RhiCommandSubmissionService& submissionService, enki::TaskScheduler* frameScheduler);

	RenderCommandList& Execute(RenderCommandList& initialGraphicsCommandList);

private:
	RhiSubmissionState ResolveBatchWaits(const FrameGraphSubmissionBatch& batch) const noexcept;
	void ExecuteBatch(const FrameGraphSubmissionBatch& batch);

	const FrameGraphPlan& m_plan;
	RhiCommandSubmissionService& m_submissionService;
	FrameGraphRecordingExecutor m_recordingExecutor;
	std::vector<RhiSubmissionToken> m_batchTokens;
	RhiSubmissionToken m_initializationToken{};
	bool m_bInitialGraphicsListAvailable = true;
};
