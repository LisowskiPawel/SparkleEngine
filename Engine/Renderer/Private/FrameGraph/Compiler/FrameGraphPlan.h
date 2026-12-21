#pragma once

#include "FrameGraph/FrameGraphPassKind.h"
#include "FrameGraph/FrameGraphQueuePreference.h"
#include "FrameGraph/Compiler/FrameGraphRecordingPlan.h"
#include "FrameGraph/PassResourceDeclaration.h"
#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Interop/ResourceState.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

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

	FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
	Type type = Type::Transition;
	ResourceState before = ResourceState::Common;
	ResourceState after = ResourceState::Common;
	std::string label;
};

struct FrameGraphAliasingBarrier
{
	std::uint32_t physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX;
	FrameGraphResourceHandle beforeHandle = FrameGraphResourceHandle::Invalid();
	FrameGraphResourceHandle afterHandle = FrameGraphResourceHandle::Invalid();
	FrameGraphPassIndex executeBeforePass = INVALID_FRAME_GRAPH_PASS_INDEX;
};

struct FrameGraphProductRoot
{
	FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
	std::string name;
	ResourceState requiredState = ResourceState::ShaderResource;
};

struct FrameGraphPassNode
{
	FrameGraphPassIndex index = INVALID_FRAME_GRAPH_PASS_INDEX;
	std::string passName;
	EFrameGraphPassKind kind = EFrameGraphPassKind::None;
	EFrameGraphQueuePreference queuePreference = EFrameGraphQueuePreference::Graphics;
	ERhiQueueType queue = ERhiQueueType::Graphics;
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
};

using FrameGraphSubmissionBatchIndex = std::uint32_t;
static constexpr FrameGraphSubmissionBatchIndex INVALID_FRAME_GRAPH_SUBMISSION_BATCH_INDEX = static_cast<FrameGraphSubmissionBatchIndex>(-1);

struct FrameGraphSubmissionBatch final
{
	FrameGraphSubmissionBatchIndex index = INVALID_FRAME_GRAPH_SUBMISSION_BATCH_INDEX;
	ERhiQueueType queue = ERhiQueueType::Graphics;
	std::vector<FrameGraphPassIndex> passes;
	std::array<std::optional<FrameGraphSubmissionBatchIndex>, RhiQueueTypeCount> waitForBatches{};
	RecordingChunkIndex recordingChunkOffset = InvalidRecordingChunkIndex;
	std::uint32_t recordingChunkCount = 0;
};

struct FrameGraphResourcePlanningState final
{
	ResourceState currentState = ResourceState::Common;
	bool bPendingAccelerationStructureBarrier = false;
	FrameGraphPassIndex lastWriterPass = INVALID_FRAME_GRAPH_PASS_INDEX;
	FrameGraphPassIndex lastAccessPass = INVALID_FRAME_GRAPH_PASS_INDEX;
	std::vector<FrameGraphPassIndex> readersSinceLastWrite;
};

struct FrameGraphTransientLifetime
{
	FrameGraphPassIndex firstExecutionIndex = INVALID_FRAME_GRAPH_PASS_INDEX;
	FrameGraphPassIndex lastExecutionIndex = INVALID_FRAME_GRAPH_PASS_INDEX;
	bool bRequiresShaderResourceView = false;
	bool bRequiresUnorderedAccessView = false;

	void RequireViewsForState(ResourceState state) noexcept;
};

struct FrameGraphTransientResourcePlan
{
	struct PhysicalAllocationPlan
	{
		std::uint32_t physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX;
		RhiTransientAllocationPool pool = RhiTransientAllocationPool::Texture;
		std::uint64_t sizeInBytes = 0;
		std::uint64_t alignment = 0;
		RhiTextureResourceDesc textureResourceDesc{};
		RhiBufferResourceDesc bufferResourceDesc{};
		RhiOptimizedClearValue optimizedClearValue{};
		ResourceState initialState = ResourceState::Common;

		bool operator==(const PhysicalAllocationPlan&) const noexcept = default;
	};

	FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
	PhysicalAllocationPlan physicalAllocation{};
	FrameGraphTransientLifetime lifetime{};
};

struct FrameGraphPlan
{
	std::vector<FrameGraphPassNode> passes;
	std::vector<FrameGraphResourcePlanningState> resourcePlanningStates;
	std::vector<FrameGraphProductRoot> productRoots;
	std::vector<FrameGraphTransientResourcePlan> transients;
	std::vector<FrameGraphPassIndex> executionOrder;
	std::vector<FrameGraphAliasingBarrier> initialTransientAliasingBarriers;
	std::vector<FrameGraphBarrier> initialBarriers;
	std::vector<FrameGraphBarrier> finalBarriers;
	std::vector<FrameGraphSubmissionBatch> submissionBatches;
	RecordingPlan recording;

	void Clear() noexcept;
};
