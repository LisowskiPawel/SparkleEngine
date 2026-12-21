#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "RHI/Public/Commands/RhiQueueCapabilities.h"

#include <cstdint>

class FrameGraphResourceRegistry;
enum class FrameGraphResourceKind : std::uint8_t;

class FrameGraphCompiler final
{
public:
	FrameGraphCompiler(
		FrameGraphPlan& plan,
		FrameGraphResourceRegistry& resourceRegistry,
		const RhiQueueCapabilities& queueCapabilities) noexcept;

	void CompileResourcePlan() noexcept;
	void CompileExecutionPlan() noexcept;

private:
	void InitializeCompilation() noexcept;
	void BuildResourceDependencies() noexcept;
	void MarkLivePasses() noexcept;
	void BuildTopologicalExecutionOrder() noexcept;
	void AssignPassQueues() noexcept;
	void BuildSubmissionBatches() noexcept;
	void AddSynchronizationDependency(FrameGraphPassNode& passRecord, FrameGraphPassIndex dependency) noexcept;
	void BuildTransientResourceLifetimes() noexcept;
	void PlanTransientAliasing() noexcept;
	void BuildResourceBarriers() noexcept;
	void InitializeBarrierDependencies() noexcept;
	void BuildPassResourceBarriers(FrameGraphPassIndex passIndex) noexcept;
	void BuildQueueOwnershipBarriers(
		FrameGraphPassIndex passIndex,
		FrameGraphPassNode& passRecord,
		const PassResourceDeclaration& declaration,
		FrameGraphResourcePlanningState& compiledResource) noexcept;
	void BuildRequiredResourceBarriers(FrameGraphPassNode& passRecord, const PassResourceDeclaration& declaration, FrameGraphResourcePlanningState& compiledResource) noexcept;
	void BuildFinalResourceBarriers() noexcept;
	static bool HasCompiledBarrier(const FrameGraphPassNode& passRecord, FrameGraphResourceHandle handle, FrameGraphBarrier::Type type) noexcept;
	void ResetCompiledResourceStatesForBarrierPlanning() noexcept;
	static ResourceState InferRequiredResourceState(const PassResourceDeclaration& declaration, FrameGraphResourceKind kind) noexcept;
	FrameGraphResourcePlanningState& GetResourcePlanningState(FrameGraphResourceHandle handle) noexcept;
	FrameGraphTransientResourcePlan* FindTransientResourcePlan(FrameGraphResourceHandle handle) noexcept;

	FrameGraphPlan& m_plan;
	FrameGraphResourceRegistry& m_resourceRegistry;
	RhiQueueCapabilities m_queueCapabilities;
};
