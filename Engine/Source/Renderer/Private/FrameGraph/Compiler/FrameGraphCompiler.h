#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "RHI/Public/Commands/RhiQueueCapabilities.h"

#include <cstdint>
#include <string_view>
#include <vector>

class FrameGraphResourceRegistry;
enum class FrameGraphResourceKind : std::uint8_t;

class FrameGraphCompiler final
{
public:
	FrameGraphCompiler(FrameGraphPlan& plan, FrameGraphResourceRegistry& resourceRegistry, const RhiQueueCapabilities& queueCapabilities) noexcept;

	void CompileResourcePlan() noexcept;
	void CompileExecutionPlan() noexcept;

private:
	void BuildResourceDependencies() noexcept;
	void MarkLivePasses() noexcept;
	void BuildTopologicalExecutionOrder() noexcept;
	void AssignPassQueues() noexcept;
	void BuildSubmissionBatches() noexcept;
	void AddSynchronizationDependency(FrameGraphPassNode& passRecord, FrameGraphPassIndex dependency) noexcept;
	void BuildTransientResourceLifetimes() noexcept;
	void PlanTransientAliasing() noexcept;
	void BuildResourceBarriers() noexcept;
	void AddTransition(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, RhiResourceState after, std::string_view label) noexcept;
	void ReleaseToCommonState(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, std::string_view label) noexcept;
	void BuildQueueOwnershipBarriers(FrameGraphPassNode& passRecord, FrameGraphResourceHandle handle) noexcept;
	void BuildRequiredResourceBarriers(FrameGraphPassNode& passRecord, const PassResourceDeclaration& declaration) noexcept;
	void BuildFinalResourceBarriers() noexcept;
	void BuildRecordingChunks(FrameGraphSubmissionBatch& batch);
	static RhiResourceState InferRequiredResourceState(const PassResourceDeclaration& declaration, FrameGraphResourceKind kind) noexcept;
	FrameGraphResourcePlanningState& GetResourcePlanningState(FrameGraphResourceHandle handle) noexcept;
	FrameGraphTransientResourcePlan* FindTransientResourcePlan(FrameGraphResourceHandle handle) noexcept;

	FrameGraphPlan& m_plan;
	FrameGraphResourceRegistry& m_resourceRegistry;
	RhiQueueCapabilities m_queueCapabilities;
};
