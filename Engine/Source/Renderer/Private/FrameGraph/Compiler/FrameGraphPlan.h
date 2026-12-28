// One frame's passes and what the compiler decides about them: barriers, queues, submission batches and recording chunks.

#pragma once

#include "FrameGraph/FrameGraphPassKind.h"
#include "FrameGraph/PassResourceDeclaration.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

struct PassCommandContext;

using FrameGraphPassIndex = std::uint32_t;
using FrameGraphBatchIndex = std::uint32_t;

// Equal states order two uses that both write in that state, such as consecutive unordered accesses.
struct FrameGraphBarrier final
{
	FrameGraphResourceHandle Handle = {};
	RhiResourceState Before = RhiResourceState::Common;
	RhiResourceState After = RhiResourceState::Common;
};

struct FrameGraphPass final
{
	std::string Name;
	FrameGraphPassKind Kind = FrameGraphPassKind::Raster;

	// Requested by the pass; the compiler falls back to graphics when the queue cannot run independently.
	RhiQueueType Queue = RhiQueueType::Graphics;
	std::string EventScopeLabel;
	std::vector<PassResourceDeclaration> Declarations;
	std::function<void(PassCommandContext&)> Execute;

	std::vector<FrameGraphBarrier> BarriersBefore;
	std::vector<FrameGraphBarrier> BarriersAfter;

	// Earlier passes on other queues that must complete first.
	std::vector<FrameGraphPassIndex> WaitForPasses;
};

// Consecutive passes recorded into one command list.
struct FrameGraphRecordingChunk final
{
	FrameGraphPassIndex FirstPass = 0;
	std::uint32_t PassCount = 0;
	bool bOnWorker = false;
};

// Consecutive passes submitted together to one queue.
struct FrameGraphSubmissionBatch final
{
	RhiQueueType Queue = RhiQueueType::Graphics;

	// The latest batch to wait for on each other queue; its completion covers that queue's earlier batches.
	std::array<std::optional<FrameGraphBatchIndex>, RhiQueueTypeCount> WaitForBatches{};
	std::vector<FrameGraphRecordingChunk> Chunks;
};

// Passes execute in the order they were added.
struct FrameGraphPlan final
{
	std::vector<FrameGraphPass> Passes;
	std::vector<FrameGraphBarrier> InitialBarriers;
	std::vector<FrameGraphBarrier> FinalBarriers;
	std::vector<FrameGraphSubmissionBatch> Batches;
};
