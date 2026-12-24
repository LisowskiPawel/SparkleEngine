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

ResourceState FrameGraphCompiler::InferRequiredResourceState(const PassResourceDeclaration& declaration, FrameGraphResourceKind kind) noexcept
{
	switch (declaration.usage)
	{
		case ResourceUsage::RenderTarget:
			assert(kind == FrameGraphResourceKind::BackBuffer || kind == FrameGraphResourceKind::ColorRenderTarget);
			return ResourceState::RenderTarget;
		case ResourceUsage::DepthRead:
			assert(kind == FrameGraphResourceKind::DepthStencil);
			return ResourceState::DepthRead;
		case ResourceUsage::DepthWrite:
			assert(kind == FrameGraphResourceKind::DepthStencil);
			return ResourceState::DepthWrite;
		case ResourceUsage::ShaderRead:
			assert(kind != FrameGraphResourceKind::BackBuffer);
			return ResourceState::ShaderResource;
		case ResourceUsage::UnorderedAccess:
			assert(kind != FrameGraphResourceKind::BackBuffer && kind != FrameGraphResourceKind::DepthStencil);
			return ResourceState::UnorderedAccess;
		case ResourceUsage::AccelerationStructureRead:
		case ResourceUsage::AccelerationStructureBuild:
			assert(kind == FrameGraphResourceKind::AccelerationStructure);
			return ResourceState::RayTracingAccelerationStructure;
		case ResourceUsage::RayTracingShaderTableRead:
			assert(kind == FrameGraphResourceKind::Buffer);
			return ResourceState::RayTracingShaderTable;
		case ResourceUsage::CopySource:
			return ResourceState::CopySource;
		case ResourceUsage::CopyDest:
			return ResourceState::CopyDest;
	}
	assert(false);
	return ResourceState::Common;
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
