#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <algorithm>

void FrameGraphCompiler::BuildResourceBarriers() noexcept
{
	for (const FrameGraphResourceRegistry::Entry& resource : m_resourceRegistry.GetResources())
	{
		GetResourcePlanningState(resource.metadata.handle).currentState = resource.runtimeState;
	}

	for (const FrameGraphPassIndex passIndex : m_plan.executionOrder)
	{
		FrameGraphPassNode& passRecord = m_plan.passes[passIndex];
		for (const PassResourceDeclaration& declaration : passRecord.declarations)
		{
			BuildQueueOwnershipBarriers(passRecord, declaration.handle);
			BuildRequiredResourceBarriers(passRecord, declaration);
			GetResourcePlanningState(declaration.handle).lastAccessPass = passIndex;
		}
	}

	BuildFinalResourceBarriers();
}

void FrameGraphCompiler::AddTransition(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, RhiResourceState after, std::string_view label) noexcept
{
	RhiResourceState& current = GetResourcePlanningState(handle).currentState;
	if (current != after)
	{
		barriers.push_back({.handle = handle, .type = FrameGraphBarrier::Type::Transition, .before = current, .after = after, .label = std::string(label)});
		current = after;
		m_resourceRegistry.GetResource(handle).runtimeState = after;
	}
}

// Another queue can only acquire a resource from the common state. Acceleration structures never leave their own state.
void FrameGraphCompiler::ReleaseToCommonState(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, std::string_view label) noexcept
{
	if (GetResourcePlanningState(handle).currentState != RhiResourceState::RayTracingAccelerationStructure)
	{
		AddTransition(barriers, handle, RhiResourceState::Common, label);
	}
}

void FrameGraphCompiler::BuildQueueOwnershipBarriers(FrameGraphPassNode& passRecord, FrameGraphResourceHandle handle) noexcept
{
	const FrameGraphPassIndex lastPass = GetResourcePlanningState(handle).lastAccessPass;
	if (lastPass == INVALID_FRAME_GRAPH_PASS_INDEX)
	{
		if (passRecord.queue != RhiQueueType::Graphics)
		{
			ReleaseToCommonState(m_plan.initialBarriers, handle, "InitialQueueRelease");
		}
	}
	else if (m_plan.passes[lastPass].queue != passRecord.queue)
	{
		AddSynchronizationDependency(passRecord, lastPass);
		ReleaseToCommonState(m_plan.passes[lastPass].compiledReleaseBarriers, handle, "QueueRelease");
	}
}

void FrameGraphCompiler::BuildRequiredResourceBarriers(FrameGraphPassNode& passRecord, const PassResourceDeclaration& declaration) noexcept
{
	FrameGraphResourcePlanningState& compiledResource = GetResourcePlanningState(declaration.handle);
	const RhiResourceState requiredState = InferRequiredResourceState(declaration, m_resourceRegistry.GetMetadata(declaration.handle).kind);
	const bool bTransition = compiledResource.currentState != requiredState;
	AddTransition(passRecord.compiledBarriers, declaration.handle, requiredState, declaration.label);

	// One barrier per pass orders every declaration of the resource against earlier passes.
	const auto addMemoryBarrier = [&](FrameGraphBarrier::Type type)
	{
		const auto isSameBarrier = [&](const FrameGraphBarrier& barrier)
		{
			return barrier.handle == declaration.handle && barrier.type == type;
		};
		if (std::ranges::none_of(passRecord.compiledBarriers, isSameBarrier))
		{
			passRecord.compiledBarriers.push_back({.handle = declaration.handle, .type = type, .before = requiredState, .after = requiredState, .label = declaration.label});
		}
	};

	if (requiredState == RhiResourceState::RayTracingAccelerationStructure)
	{
		if (compiledResource.bPendingAccelerationStructureBarrier)
		{
			addMemoryBarrier(FrameGraphBarrier::Type::AccelerationStructure);
		}
		compiledResource.bPendingAccelerationStructureBarrier = declaration.usage == ResourceUsage::AccelerationStructureBuild;
	}
	else if (requiredState == RhiResourceState::UnorderedAccess && !bTransition)
	{
		addMemoryBarrier(FrameGraphBarrier::Type::UnorderedAccess);
	}
}

void FrameGraphCompiler::BuildFinalResourceBarriers() noexcept
{
	for (const FrameGraphResourceRegistry::Entry& resource : m_resourceRegistry.GetResources())
	{
		const FrameGraphResourceMetadata& metadata = resource.metadata;
		const FrameGraphPassIndex lastPass = GetResourcePlanningState(metadata.handle).lastAccessPass;
		if (lastPass != INVALID_FRAME_GRAPH_PASS_INDEX && m_plan.passes[lastPass].queue != RhiQueueType::Graphics)
		{
			ReleaseToCommonState(m_plan.passes[lastPass].compiledReleaseBarriers, metadata.handle, "FinalQueueRelease");
		}

		// Cached transient resources also cross the frame boundary. Release their
		// last non-graphics use before a graphics frame-begin transition can run.
		const bool bLiveAcrossFrames = metadata.ownership != FrameGraphResourceOwnership::Transient || metadata.kind == FrameGraphResourceKind::DepthStencil;
		if (bLiveAcrossFrames && metadata.finalState != RhiResourceState::Undefined)
		{
			AddTransition(m_plan.finalBarriers, metadata.handle, metadata.finalState, "FinalState");
		}
	}
}
