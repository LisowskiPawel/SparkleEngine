#pragma once

#include "FrameGraph/FrameGraphPassKind.h"
#include "FrameGraph/Compiler/FrameGraphRecordingPlan.h"
#include "FrameGraph/PassResourceDeclaration.h"
#include "FrameGraph/Resources/FrameGraphPhysicalResource.h"
#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

struct PassCommandContext;

using FrameGraphPassIndex = std::uint32_t;

static constexpr FrameGraphPassIndex INVALID_FRAME_GRAPH_PASS_INDEX = static_cast<FrameGraphPassIndex>(-1);
static constexpr std::uint32_t INVALID_FRAME_GRAPH_RESOURCE_INDEX = FrameGraphResourceHandle::INVALID_INDEX;

enum class FrameGraphPassExecutionModel : std::uint8_t
{
	Callback,
	TypedShader,
};

struct FrameGraphBarrier
{
	enum class Type : std::uint8_t
	{
		Transition,
		UnorderedAccess,
		AccelerationStructure
	};

	FrameGraphResourceHandle handle = {};
	Type type = Type::Transition;
	RhiResourceState before = RhiResourceState::Common;
	RhiResourceState after = RhiResourceState::Common;
	std::string label;
};

struct FrameGraphAliasingBarrier
{
	std::uint32_t physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX;
	FrameGraphResourceHandle beforeHandle = {};
	FrameGraphResourceHandle afterHandle = {};
	FrameGraphPassIndex executeBeforePass = INVALID_FRAME_GRAPH_PASS_INDEX;
};

struct FrameGraphPassNode
{
	using ExecuteCallback = std::function<void(PassCommandContext&)>;

	FrameGraphPassIndex index = INVALID_FRAME_GRAPH_PASS_INDEX;
	std::string passName;
	FrameGraphPassKind kind = FrameGraphPassKind::None;
	// Requested by the pass; the compiler falls back to graphics when the queue cannot run independently.
	RhiQueueType queue = RhiQueueType::Graphics;
	std::string eventScopeLabel;
	std::vector<PassResourceDeclaration> declarations;
	std::vector<FrameGraphPassIndex> dependsOn;
	std::vector<FrameGraphPassIndex> successors;
	bool bAlive = false;
	bool bWritesBackBuffer = false;
	std::vector<FrameGraphAliasingBarrier> transientAliasingBarriers;
	std::vector<FrameGraphBarrier> compiledBarriers;
	std::vector<FrameGraphBarrier> compiledReleaseBarriers;
	FrameGraphPassExecutionModel executionModel = FrameGraphPassExecutionModel::Callback;
	ExecuteCallback execute;
	std::function<void()> prepare;
};

using FrameGraphSubmissionBatchIndex = std::uint32_t;
static constexpr FrameGraphSubmissionBatchIndex INVALID_FRAME_GRAPH_SUBMISSION_BATCH_INDEX = static_cast<FrameGraphSubmissionBatchIndex>(-1);

struct FrameGraphSubmissionBatch final
{
	FrameGraphSubmissionBatchIndex index = INVALID_FRAME_GRAPH_SUBMISSION_BATCH_INDEX;
	RhiQueueType queue = RhiQueueType::Graphics;
	std::vector<FrameGraphPassIndex> passes;
	std::array<std::optional<FrameGraphSubmissionBatchIndex>, RhiQueueTypeCount> waitForBatches{};
	RecordingChunkIndex recordingChunkOffset = InvalidRecordingChunkIndex;
	std::uint32_t recordingChunkCount = 0;
};

struct FrameGraphResourcePlanningState final
{
	RhiResourceState currentState = RhiResourceState::Common;
	bool bPendingAccelerationStructureBarrier = false;
	FrameGraphPassIndex lastWriterPass = INVALID_FRAME_GRAPH_PASS_INDEX;
	FrameGraphPassIndex lastAccessPass = INVALID_FRAME_GRAPH_PASS_INDEX;
	std::vector<FrameGraphPassIndex> readersSinceLastWrite;
};

struct FrameGraphTransientAllocation
{
	FrameGraphResourceHandle handle = {};
	std::uint32_t physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX;
	RhiTransientAllocationPool pool = RhiTransientAllocationPool::Texture;
	std::uint64_t sizeInBytes = 0;
	std::uint64_t alignment = 0;
	RhiTextureResourceDesc textureResourceDesc{};
	RhiBufferResourceDesc bufferResourceDesc{};
	RhiOptimizedClearValue optimizedClearValue{};
	RhiResourceState initialState = RhiResourceState::Common;
	FrameGraphResourceViewRequirements views;

	bool operator==(const FrameGraphTransientAllocation&) const noexcept = default;
};

// First and last positions are indices into the execution order.
struct FrameGraphTransientResourcePlan
{
	FrameGraphTransientAllocation allocation = {};
	std::uint32_t firstPosition = INVALID_FRAME_GRAPH_PASS_INDEX;
	std::uint32_t lastPosition = INVALID_FRAME_GRAPH_PASS_INDEX;
};

struct FrameGraphPlan
{
	std::vector<FrameGraphPassNode> passes;
	std::vector<FrameGraphResourcePlanningState> resourcePlanningStates;
	std::vector<FrameGraphResourceHandle> exportedTextures;
	std::vector<FrameGraphTransientResourcePlan> transients;
	std::vector<FrameGraphPassIndex> executionOrder;
	std::vector<FrameGraphAliasingBarrier> initialTransientAliasingBarriers;
	std::vector<FrameGraphBarrier> initialBarriers;
	std::vector<FrameGraphBarrier> finalBarriers;
	std::vector<FrameGraphSubmissionBatch> submissionBatches;
	RecordingPlan recording;
};
