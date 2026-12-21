#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <cstdint>
#include <span>
#include <vector>

using RecordingChunkIndex = std::uint32_t;

static constexpr RecordingChunkIndex InvalidRecordingChunkIndex = static_cast<RecordingChunkIndex>(-1);

struct SubmissionOrderKey final
{
	std::uint32_t Batch = 0;
	std::uint32_t Position = 0;
};

enum class RecordingContextRequirement : std::uint8_t
{
	Coordinator,
	ExclusiveLease,
};

struct RecordingChunk final
{
	RecordingChunkIndex Index = InvalidRecordingChunkIndex;
	std::uint32_t PassCount = 0;
	ERhiQueueType Queue = ERhiQueueType::Graphics;
	RecordingContextRequirement ContextRequirement = RecordingContextRequirement::Coordinator;
	std::uint32_t EstimatedRecordingCost = 0;
	SubmissionOrderKey SubmissionOrder;
};

struct RecordingRange final
{
	std::size_t ChunkCount;
	bool bParallel;
};

struct RecordingPlan final
{
	static constexpr std::uint32_t TargetParallelChunkCost = 16;
	static constexpr std::uint32_t MinimumParallelRecordingCost = 32;
	static constexpr std::uint32_t MaximumChunksPerSubmissionBatch = 8;

	static RecordingRange GetNextRange(std::span<const RecordingChunk> remaining) noexcept;

	std::vector<RecordingChunk> Chunks;

	void Clear() noexcept { Chunks.clear(); }
};
