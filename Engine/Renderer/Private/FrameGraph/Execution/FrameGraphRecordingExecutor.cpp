#include "PCH.h"

#include "FrameGraph/Execution/FrameGraphRecordingExecutor.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Debug/RendererCVars.h"
#include "RHI/Public/Commands/RhiCommandSubmissionService.h"

#include <TaskScheduler.h>
#include <atomic>
#include <cassert>
#include <utility>

FrameGraphRecordingExecutor::FrameGraphRecordingExecutor(
	const FrameGraph& frameGraph,
	const FrameGraphPlan& plan,
	RhiCommandSubmissionService& submissionService,
	enki::TaskScheduler* frameScheduler) noexcept :
	m_plan(plan),
	m_submissionService(submissionService),
	m_frameScheduler(frameScheduler),
	m_chunkRecorder(frameGraph, plan)
{
}

std::span<RhiCommandRecordingLease> FrameGraphRecordingExecutor::RecordBatch(const FrameGraphSubmissionBatch& batch, RhiCommandRecordingLease initializationLease)
{
	assert(batch.recordingChunkCount != 0 && batch.recordingChunkCount <= m_leases.size());
	const auto chunks = std::span(m_plan.recording.Chunks).subspan(batch.recordingChunkOffset, batch.recordingChunkCount);
	if (!ShouldRecordBatchInParallel(batch))
	{
		return RecordSerialBatch(chunks, std::move(initializationLease));
	}
	return RecordBatchChunks(chunks, std::move(initializationLease));
}

bool FrameGraphRecordingExecutor::ShouldRecordBatchInParallel(const FrameGraphSubmissionBatch& batch) const noexcept
{
	const bool bParallelRecordingEnabled = CVarRendererParallelFrameGraphRecording.Get() && batch.recordingChunkCount >= 2;
	const bool bCanUseScheduler = bParallelRecordingEnabled && m_frameScheduler;
	return bCanUseScheduler && m_frameScheduler->GetConfig().numTaskThreadsToCreate >= 2;
}

std::span<RhiCommandRecordingLease> FrameGraphRecordingExecutor::RecordSerialBatch(std::span<const RecordingChunk> chunks, RhiCommandRecordingLease initializationLease)
{
	auto& lease = m_leases.front();
	const auto queue = chunks.front().Queue;
	lease = initializationLease.IsValid() ? std::move(initializationLease) : m_submissionService.AcquireCommandRecordingLease(queue);
	RenderCommandList& commandList = lease.GetCommandList();
	for (const auto& chunk : chunks)
	{
		m_chunkRecorder.Record(chunk, commandList);
	}
	lease.Close();
	return std::span(m_leases).first(1);
}

std::span<RhiCommandRecordingLease> FrameGraphRecordingExecutor::RecordBatchChunks(std::span<const RecordingChunk> chunks, RhiCommandRecordingLease initializationLease)
{
	const bool bUsesInitializationLease = initializationLease.IsValid();
	AcquireBatchLeases(chunks, std::move(initializationLease));
	const auto leases = std::span(m_leases).first(chunks.size());
	std::size_t first = 0;
	if (bUsesInitializationLease)
	{
		RecordChunk(chunks.front(), leases.front());
		++first;
	}

	while (first < chunks.size())
	{
		const auto remaining = chunks.subspan(first);
		const auto range = RecordingPlan::GetNextRange(remaining);
		if (range.bParallel)
		{
			RecordParallelRange(remaining.first(range.ChunkCount), leases.subspan(first, range.ChunkCount));
		}
		else
		{
			for (std::size_t offset = 0; offset < range.ChunkCount; ++offset)
			{
				RecordChunk(remaining[offset], leases[first + offset]);
			}
		}
		first += range.ChunkCount;
	}
	return leases;
}

void FrameGraphRecordingExecutor::AcquireBatchLeases(std::span<const RecordingChunk> chunks, RhiCommandRecordingLease initializationLease)
{
	std::size_t first = 0;
	if (initializationLease.IsValid())
	{
		m_leases.front() = std::move(initializationLease);
		++first;
	}
	for (std::size_t index = first; index < chunks.size(); ++index)
	{
		const auto& chunk = chunks[index];
		const auto owner = chunk.ContextRequirement == RecordingContextRequirement::Coordinator ? RhiCommandRecordingOwner::Coordinator : RhiCommandRecordingOwner::Worker;
		m_leases[index] = m_submissionService.AcquireCommandRecordingLease(chunk.Queue, owner);
	}
}

void FrameGraphRecordingExecutor::RecordChunk(const RecordingChunk& chunk, RhiCommandRecordingLease& lease) const
{
	m_chunkRecorder.Record(chunk, lease.GetCommandList());
	lease.Close();
}

struct FrameGraphRecordingExecutor::ChunkTask final : enki::IPinnedTask
{
	const FrameGraphRecordingExecutor* Owner = nullptr;
	const RecordingChunk* Chunk = nullptr;
	RhiCommandRecordingLease* Lease = nullptr;
	std::atomic<bool>* bSucceeded = nullptr;

	void Execute() noexcept override
	{
		try
		{
			Owner->RecordChunk(*Chunk, *Lease);
		}
		catch (...)
		{
			*Lease = RhiCommandRecordingLease{};
			*bSucceeded = false;
		}
	}
};

void FrameGraphRecordingExecutor::RecordParallelRange(std::span<const RecordingChunk> chunks, std::span<RhiCommandRecordingLease> leases)
{
	std::atomic<bool> bSucceeded{true};
	std::array<ChunkTask, RecordingPlan::MaximumChunksPerSubmissionBatch> tasks;
	const auto config = m_frameScheduler->GetConfig();
	const auto active = std::span(tasks).first(chunks.size());
	for (std::uint32_t offset = 0; offset < active.size(); ++offset)
	{
		auto& task = active[offset];
		task.Owner = this;
		task.Chunk = &chunks[offset];
		task.Lease = &leases[offset];
		task.bSucceeded = &bSucceeded;
		task.threadNum = config.numExternalTaskThreads + 1 + offset % config.numTaskThreadsToCreate;
		m_frameScheduler->AddPinnedTask(&task);
	}
	for (const auto& task : active)
	{
		m_frameScheduler->WaitforTask(&task);
	}
	if (!bSucceeded.load())
	{
		throw Diagnostics::Error("Frame recording failed before batch submission.");
	}
}
