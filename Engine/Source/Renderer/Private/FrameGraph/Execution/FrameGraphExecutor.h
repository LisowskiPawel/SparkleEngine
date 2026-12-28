// Runs the compiled frame: records each batch, on the render thread or spread over the frame-critical workers, and submits it to its queue.

#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"

#include <span>
#include <string_view>
#include <vector>

class FrameGraphPassResources;
class RhiCommandListExecutor;
class TaskLanes;

class FrameGraphExecutor final
{
public:
	FrameGraphExecutor(const FrameGraphPassResources& resources, const FrameGraphPlan& plan, RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks);

	// Leaves the graphics command list open for whoever records after the graph, such as the UI.
	void Execute();

private:
	struct ChunkTask;

	void SubmitBatch(const FrameGraphSubmissionBatch& batch);
	bool RecordsInParallel(const FrameGraphSubmissionBatch& batch) const noexcept;
	std::vector<RhiCommandRecordingLease> RecordSerially(const FrameGraphSubmissionBatch& batch) const;
	std::vector<RhiCommandRecordingLease> RecordInParallel(const FrameGraphSubmissionBatch& batch) const;
	void WaitForWorkers(std::span<const ChunkTask> tasks) const;

	void RecordChunk(const FrameGraphRecordingChunk& chunk, RhiCommandList& commandList) const;
	void RecordPass(const FrameGraphPass& pass, RhiCommandList& commandList) const;
	void RecordBarriers(RhiCommandList& commandList, std::string_view passName, std::span<const FrameGraphBarrier> barriers) const;

	const FrameGraphPassResources& m_resources;
	const FrameGraphPlan& m_plan;
	RhiCommandListExecutor& m_commandListExecutor;
	const TaskLanes& m_tasks;
	RhiSubmissionToken m_initializationToken;
	std::vector<RhiSubmissionToken> m_batchTokens;
};
