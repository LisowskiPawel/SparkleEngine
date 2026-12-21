#include "FrameGraphCompiler.h"

#include "FrameGraph/Compiler/FrameGraphRecordingPlanCompiler.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <algorithm>
#include <cassert>

FrameGraphCompiler::FrameGraphCompiler(
	FrameGraphPlan& plan,
	FrameGraphResourceRegistry& resourceRegistry,
	const RhiQueueCapabilities& queueCapabilities) noexcept :
	m_plan(plan),
	m_resourceRegistry(resourceRegistry),
	m_queueCapabilities(queueCapabilities)
{
}

void FrameGraphCompiler::CompileResourcePlan() noexcept
{
	InitializeCompilation();
	BuildResourceDependencies();
	FinalizePassDependencies();
	AssignPassQueues();
	BuildTransientResourceLifetimes();
	BuildTransientPhysicalBlockAssignments();
	BuildTransientAliasingBarriers();
}

void FrameGraphCompiler::CompileExecutionPlan() noexcept
{
	BuildResourceBarriers();
	BuildSubmissionBatches();
	FrameGraphRecordingPlanCompiler(m_plan, m_resourceRegistry).Compile();
}

void FrameGraphCompiler::InitializeCompilation() noexcept
{
	m_plan.resourcePlanningStates.clear();
	m_plan.resourcePlanningStates.resize(m_resourceRegistry.GetResources().size());
	m_plan.executionOrder.clear();
	m_plan.executionOrder.reserve(m_plan.passes.size());
	m_plan.initialBarriers.clear();
	m_plan.finalBarriers.clear();
	m_plan.submissionBatches.clear();

	for (FrameGraphPassNode& passRecord : m_plan.passes)
	{
		passRecord.dependsOn.clear();
		passRecord.successors.clear();
		passRecord.bAlive = true;
		passRecord.compiledBarriers.clear();
		passRecord.compiledReleaseBarriers.clear();
		passRecord.synchronizationDependencies.clear();
	}
}

void FrameGraphCompiler::ResetCompiledResourceStatesForBarrierPlanning() noexcept
{
	const auto& registered = m_resourceRegistry.GetResources();
	for (std::size_t index = 0; index < m_plan.resourcePlanningStates.size(); ++index)
	{
		auto& state = m_plan.resourcePlanningStates[index];
		state.currentState = registered[index].runtimeState;
		state.bPendingAccelerationStructureBarrier = false;
		state.lastAccessPass = INVALID_FRAME_GRAPH_PASS_INDEX;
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
		case ResourceUsage::Present:
			assert(kind == FrameGraphResourceKind::BackBuffer);
			return ResourceState::Present;
	}
	assert(false);
	return ResourceState::Common;
}

FrameGraphResourcePlanningState& FrameGraphCompiler::GetResourcePlanningState(FrameGraphResourceHandle handle) noexcept
{
	assert(m_resourceRegistry.IsRegistered(handle));
	return m_plan.resourcePlanningStates[handle.index];
}

const FrameGraphResourcePlanningState& FrameGraphCompiler::GetResourcePlanningState(FrameGraphResourceHandle handle) const noexcept
{
	assert(m_resourceRegistry.IsRegistered(handle));
	return m_plan.resourcePlanningStates[handle.index];
}

FrameGraphTransientResourcePlan* FrameGraphCompiler::FindTransientResourcePlan(FrameGraphResourceHandle handle) noexcept
{
	const auto it = std::find_if(
		m_plan.transients.resources.begin(),
		m_plan.transients.resources.end(),
		[handle](const FrameGraphTransientResourcePlan& transientPlan) { return transientPlan.handle == handle; });

	return it != m_plan.transients.resources.end() ? &(*it) : nullptr;
}

const FrameGraphTransientResourcePlan* FrameGraphCompiler::FindTransientResourcePlan(FrameGraphResourceHandle handle) const noexcept
{
	const auto it = std::find_if(
		m_plan.transients.resources.begin(),
		m_plan.transients.resources.end(),
		[handle](const FrameGraphTransientResourcePlan& transientPlan) { return transientPlan.handle == handle; });

	return it != m_plan.transients.resources.end() ? &(*it) : nullptr;
}
