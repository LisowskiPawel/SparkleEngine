#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Execution/FrameGraphRecordingChunkRecorder.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"

#include <array>
#include <cstdint>
#include <span>

class FrameGraph;
class RhiCommandSubmissionService;

namespace enki
{
	class TaskScheduler;
}

class FrameGraphRecordingExecutor final
{
public:
	FrameGraphRecordingExecutor(const FrameGraph& frameGraph, const FrameGraphPlan& plan, RhiCommandSubmissionService& submissionService, enki::TaskScheduler* frameScheduler) noexcept;

	std::span<RhiCommandRecordingLease> RecordBatch(const FrameGraphSubmissionBatch& batch, RhiCommandRecordingLease initializationLease);

private:
	bool ShouldRecordBatchInParallel(const FrameGraphSubmissionBatch& batch) const noexcept;
	std::span<RhiCommandRecordingLease> RecordSerialBatch(std::span<const RecordingChunk> chunks, RhiCommandRecordingLease initializationLease);
	std::span<RhiCommandRecordingLease> RecordBatchChunks(std::span<const RecordingChunk> chunks, RhiCommandRecordingLease initializationLease);
	void AcquireBatchLeases(std::span<const RecordingChunk> chunks, RhiCommandRecordingLease initializationLease);
	void RecordChunk(const RecordingChunk& chunk, RhiCommandRecordingLease& lease) const;
	struct ChunkTask;
	void RecordParallelRange(std::span<const RecordingChunk> chunks, std::span<RhiCommandRecordingLease> leases);

	const FrameGraphPlan& m_plan;
	RhiCommandSubmissionService& m_submissionService;
	enki::TaskScheduler* m_frameScheduler = nullptr;
	FrameGraphRecordingChunkRecorder m_chunkRecorder;
	std::array<RhiCommandRecordingLease, RecordingPlan::MaximumChunksPerSubmissionBatch> m_leases;
};
