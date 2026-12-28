// Turns the passes a frame declared into an execution plan: which run, on which queue, behind which barriers, and in which command list.

#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

struct FrameGraphResource;

class FrameGraphCompiler final
{
public:
	FrameGraphCompiler(FrameGraphPlan& plan, std::span<const FrameGraphResource> resources, const RhiQueueCapabilities& queueCapabilities) noexcept;

	// Removes the passes nobody needs and settles the queue of the others.
	void CompilePasses();

	// Needs the GPU object behind every resource, so it runs once transient resources are allocated.
	void CompileSubmission();

private:
	// Barriers follow the GPU object, which several transient resources of a frame may share.
	struct ResourceUse final
	{
		RhiResourceState State = RhiResourceState::Common;
		std::optional<FrameGraphPassIndex> LastPass;
		bool bBuiltByLastPass = false;
	};

	void CullPasses();
	void AssignQueues() noexcept;

	void BuildPassBarriers(FrameGraphPassIndex passIndex);
	void AcquireOnQueue(FrameGraphPassIndex passIndex, FrameGraphResourceHandle handle, ResourceUse& use);
	void BuildFinalBarriers();

	void BuildSubmissionBatches();
	void JoinOrOpenBatch(const FrameGraphPass& pass, std::span<const FrameGraphBatchIndex> passBatches);
	ResourceUse& GetUse(FrameGraphResourceHandle handle);

	FrameGraphPlan& m_plan;
	std::span<const FrameGraphResource> m_resources;
	const RhiQueueCapabilities& m_queueCapabilities;
	std::unordered_map<const void*, ResourceUse> m_uses;
};
