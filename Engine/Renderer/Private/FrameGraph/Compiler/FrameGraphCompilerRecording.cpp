#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include <cassert>
#include <span>

static RecordingContextRequirement ResolveContextRequirement(const FrameGraphPassNode& pass) noexcept
{
	const bool bTypedShader = pass.executionModel == FrameGraphPassExecutionModel::TypedShader;
	return bTypedShader && !pass.bWritesBackBuffer ? RecordingContextRequirement::ExclusiveLease : RecordingContextRequirement::Coordinator;
}

static std::uint32_t EstimateRecordingCost(const FrameGraphPassNode& pass) noexcept
{
	const std::size_t barrierCount = pass.transientAliasingBarriers.size() + pass.compiledBarriers.size() + pass.compiledReleaseBarriers.size();
	return static_cast<std::uint32_t>(1 + pass.declarations.size() + barrierCount);
}

static bool HasParallelRecordingRange(std::span<const RecordingChunk> remaining) noexcept
{
	while (!remaining.empty())
	{
		const RecordingRange range = RecordingPlan::GetNextRange(remaining);
		if (range.bParallel)
		{
			return true;
		}
		remaining = remaining.subspan(range.ChunkCount);
	}
	return false;
}

void FrameGraphCompiler::BuildRecordingChunks(FrameGraphSubmissionBatch& batch)
{
	assert(!batch.passes.empty());
	auto& chunks = m_plan.recording.Chunks;
	batch.recordingChunkOffset = static_cast<RecordingChunkIndex>(chunks.size());
	for (std::uint32_t position = 0; position < batch.passes.size(); ++position)
	{
		const FrameGraphPassNode& pass = m_plan.passes[batch.passes[position]];
		const RecordingContextRequirement context = ResolveContextRequirement(pass);
		const bool bContinuesChunk = chunks.size() > batch.recordingChunkOffset && chunks.back().ContextRequirement == context;
		const bool bParallelChunk = context == RecordingContextRequirement::ExclusiveLease;
		if (!bContinuesChunk || (bParallelChunk && chunks.back().EstimatedRecordingCost >= RecordingPlan::TargetParallelChunkCost))
		{
			chunks.push_back(
				RecordingChunk{
					.Index = static_cast<RecordingChunkIndex>(chunks.size()),
					.Queue = batch.queue,
					.ContextRequirement = context,
					.SubmissionOrder = {.Batch = batch.index, .Position = position}
				});
		}
		++chunks.back().PassCount;
		chunks.back().EstimatedRecordingCost += EstimateRecordingCost(pass);
	}

	const auto batchChunks = std::span(chunks).subspan(batch.recordingChunkOffset);
	if (batchChunks.size() > RecordingPlan::MaximumChunksPerSubmissionBatch || !HasParallelRecordingRange(batchChunks))
	{
		// Too little parallel work, or too much fragmentation: the coordinator records the whole batch.
		RecordingChunk& merged = batchChunks.front();
		merged.ContextRequirement = RecordingContextRequirement::Coordinator;
		for (const RecordingChunk& chunk : batchChunks.subspan(1))
		{
			merged.PassCount += chunk.PassCount;
			merged.EstimatedRecordingCost += chunk.EstimatedRecordingCost;
		}
		chunks.resize(batch.recordingChunkOffset + 1);
	}
	batch.recordingChunkCount = static_cast<std::uint32_t>(chunks.size() - batch.recordingChunkOffset);
}
