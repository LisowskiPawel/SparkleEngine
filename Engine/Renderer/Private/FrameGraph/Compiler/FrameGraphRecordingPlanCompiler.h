#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"

#include <cstdint>

class FrameGraphRecordingPlanCompiler final
{
public:
	explicit FrameGraphRecordingPlanCompiler(FrameGraphPlan& plan) noexcept;

	void Compile();

private:
	void BuildBatchChunks(FrameGraphSubmissionBatch& batch);
	bool HasParallelRecordingRange(const FrameGraphSubmissionBatch& batch) const noexcept;
	static RecordingContextRequirement ResolveContextRequirement(const FrameGraphPassNode& pass) noexcept;
	static std::uint32_t EstimateRecordingCost(const FrameGraphPassNode& pass) noexcept;

	FrameGraphPlan& m_plan;
};
