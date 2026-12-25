#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <algorithm>
#include <cassert>

FrameGraphCompiler::FrameGraphCompiler(FrameGraphPlan& plan, FrameGraphResourceRegistry& resourceRegistry, const RhiQueueCapabilities& queueCapabilities) noexcept :
	m_plan(plan),
	m_resourceRegistry(resourceRegistry),
	m_queueCapabilities(queueCapabilities)
{
}

void FrameGraphCompiler::CompileResourcePlan() noexcept
{
	m_plan.resourcePlanningStates.resize(m_resourceRegistry.GetResources().size());
	BuildResourceDependencies();
	MarkLivePasses();
	BuildTopologicalExecutionOrder();
	AssignPassQueues();
	BuildTransientResourceLifetimes();
	PlanTransientAliasing();
}

void FrameGraphCompiler::CompileExecutionPlan() noexcept
{
	BuildResourceBarriers();
	BuildSubmissionBatches();
	for (FrameGraphSubmissionBatch& batch : m_plan.submissionBatches)
	{
		BuildRecordingChunks(batch);
	}
}

RhiResourceState FrameGraphCompiler::InferRequiredResourceState(const PassResourceDeclaration& declaration, FrameGraphResourceKind kind) noexcept
{
	switch (declaration.usage)
	{
		case ResourceUsage::RenderTarget:
			assert(kind == FrameGraphResourceKind::BackBuffer || kind == FrameGraphResourceKind::ColorRenderTarget);
			return RhiResourceState::RenderTarget;
		case ResourceUsage::DepthRead:
			assert(kind == FrameGraphResourceKind::DepthStencil);
			return RhiResourceState::DepthRead;
		case ResourceUsage::DepthWrite:
			assert(kind == FrameGraphResourceKind::DepthStencil);
			return RhiResourceState::DepthWrite;
		case ResourceUsage::ShaderRead:
			assert(kind != FrameGraphResourceKind::BackBuffer);
			return RhiResourceState::ShaderResource;
		case ResourceUsage::UnorderedAccess:
			assert(kind != FrameGraphResourceKind::BackBuffer && kind != FrameGraphResourceKind::DepthStencil);
			return RhiResourceState::UnorderedAccess;
		case ResourceUsage::AccelerationStructureRead:
		case ResourceUsage::AccelerationStructureBuild:
			assert(kind == FrameGraphResourceKind::AccelerationStructure);
			return RhiResourceState::RayTracingAccelerationStructure;
		case ResourceUsage::RayTracingShaderTableRead:
			assert(kind == FrameGraphResourceKind::Buffer);
			return RhiResourceState::RhiRayTracingShaderTable;
		case ResourceUsage::CopySource:
			return RhiResourceState::CopySource;
		case ResourceUsage::CopyDest:
			return RhiResourceState::CopyDest;
	}
	assert(false);
	return RhiResourceState::Common;
}

FrameGraphResourcePlanningState& FrameGraphCompiler::GetResourcePlanningState(FrameGraphResourceHandle handle) noexcept
{
	assert(m_resourceRegistry.IsRegistered(handle));
	return m_plan.resourcePlanningStates[handle.index];
}

FrameGraphTransientResourcePlan* FrameGraphCompiler::FindTransientResourcePlan(FrameGraphResourceHandle handle) noexcept
{
	const auto it = std::ranges::find(m_plan.transients, handle, [](const FrameGraphTransientResourcePlan& transient) { return transient.allocation.handle; });
	return it != m_plan.transients.end() ? &*it : nullptr;
}
