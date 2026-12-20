#include "FrameGraph/Compiler/FrameGraphRecordingPlanCompiler.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <cassert>

FrameGraphRecordingPlanCompiler::FrameGraphRecordingPlanCompiler(FrameGraphPlan& plan, const FrameGraphResourceRegistry& resourceRegistry) noexcept :
	m_plan(plan),
	m_resourceRegistry(resourceRegistry)
{
}

void FrameGraphRecordingPlanCompiler::Compile()
{
	m_plan.recording.Clear();
	for (auto& batch : m_plan.submissionBatches)
	{
		BuildBatchChunks(batch);
	}
}

void FrameGraphRecordingPlanCompiler::BuildBatchChunks(FrameGraphSubmissionBatch& batch)
{
	assert(!batch.passes.empty());
	auto& chunks = m_plan.recording.Chunks;
	const auto firstChunk = static_cast<RecordingChunkIndex>(chunks.size());
	batch.recordingChunkOffset = firstChunk;

	std::uint32_t batchCost = 0;
	for (std::uint32_t position = 0; position < batch.passes.size(); ++position)
	{
		const auto& pass = m_plan.passes[batch.passes[position]];
		const auto context = ResolveContextRequirement(pass);
		const auto cost = EstimateRecordingCost(pass);
		batchCost += cost;

		RecordingChunk* tail = chunks.size() > firstChunk ? &chunks.back() : nullptr;
		if (tail && tail->ContextRequirement == context)
		{
			const bool bFitsChunk = context == RecordingContextRequirement::Coordinator || tail->EstimatedRecordingCost < RecordingPlan::TargetParallelChunkCost;
			if (bFitsChunk)
			{
				++tail->PassCount;
				tail->EstimatedRecordingCost += cost;
				continue;
			}
		}

		chunks.push_back(
			RecordingChunk{
				.Index = static_cast<RecordingChunkIndex>(chunks.size()),
				.PassCount = 1,
				.Queue = batch.queue,
				.ContextRequirement = context,
				.EstimatedRecordingCost = cost,
				.SubmissionOrder = {.Batch = batch.index, .Position = position}
			});
	}

	batch.recordingChunkCount = static_cast<std::uint32_t>(chunks.size() - firstChunk);
	if (batch.recordingChunkCount > RecordingPlan::MaximumChunksPerSubmissionBatch || !HasParallelRecordingRange(batch))
	{
		chunks.resize(firstChunk);
		chunks.push_back(
			RecordingChunk{
				.Index = firstChunk,
				.PassCount = static_cast<std::uint32_t>(batch.passes.size()),
				.Queue = batch.queue,
				.ContextRequirement = RecordingContextRequirement::Coordinator,
				.EstimatedRecordingCost = batchCost,
				.SubmissionOrder = {.Batch = batch.index, .Position = 0}
			});
		batch.recordingChunkCount = 1;
	}
}

bool FrameGraphRecordingPlanCompiler::HasParallelRecordingRange(const FrameGraphSubmissionBatch& batch) const noexcept
{
	std::uint32_t rangeChunkCount = 0;
	std::uint32_t rangeCost = 0;
	const RecordingChunkIndex endChunk = batch.recordingChunkOffset + batch.recordingChunkCount;

	for (RecordingChunkIndex chunkIndex = batch.recordingChunkOffset; chunkIndex < endChunk; ++chunkIndex)
	{
		const RecordingChunk& chunk = m_plan.recording.Chunks[chunkIndex];
		if (chunk.ContextRequirement != RecordingContextRequirement::ExclusiveLease)
		{
			rangeChunkCount = 0;
			rangeCost = 0;
			continue;
		}

		++rangeChunkCount;
		rangeCost += chunk.EstimatedRecordingCost;
		if (rangeChunkCount >= 2 && rangeCost >= RecordingPlan::MinimumParallelRecordingCost)
		{
			return true;
		}
	}

	return false;
}

RecordingContextRequirement FrameGraphRecordingPlanCompiler::ResolveContextRequirement(const FrameGraphPassNode& pass) const noexcept
{
	const bool bExternalOrCallback = pass.kind == EFrameGraphPassKind::ExternalProvider || pass.executionModel == FrameGraphPassExecutionModel::Callback;
	if (bExternalOrCallback || WritesPresentationResource(pass))
	{
		return RecordingContextRequirement::Coordinator;
	}
	return RecordingContextRequirement::ExclusiveLease;
}

std::uint32_t FrameGraphRecordingPlanCompiler::EstimateRecordingCost(const FrameGraphPassNode& pass) noexcept
{
	return 1u + static_cast<std::uint32_t>(pass.declarations.size()) + static_cast<std::uint32_t>(pass.transientAliasingBarriers.size()) + static_cast<std::uint32_t>(pass.compiledBarriers.size())
		+ static_cast<std::uint32_t>(pass.compiledReleaseBarriers.size());
}

bool FrameGraphRecordingPlanCompiler::WritesPresentationResource(const FrameGraphPassNode& pass) const noexcept
{
	for (const PassResourceDeclaration& declaration : pass.declarations)
	{
		if (declaration.usage == ResourceUsage::Present)
		{
			return true;
		}

		if (!declaration.handle.IsValid() || !WritesToUsage(declaration.usage))
		{
			continue;
		}

		if (m_resourceRegistry.GetMetadata(declaration.handle).kind == FrameGraphResourceKind::BackBuffer)
		{
			return true;
		}
	}

	return false;
}
