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
	RecordingContextRequirement ResolveContextRequirement(const FrameGraphPassNode& pass) const noexcept;
	static std::uint32_t EstimateRecordingCost(const FrameGraphPassNode& pass) noexcept;
	bool WritesPresentationResource(const FrameGraphPassNode& pass) const noexcept;

	FrameGraphPlan& m_plan;
};
