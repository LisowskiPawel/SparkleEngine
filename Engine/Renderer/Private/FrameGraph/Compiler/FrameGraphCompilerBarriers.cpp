#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <algorithm>

void FrameGraphCompiler::BuildResourceBarriers() noexcept
{
	ResetCompiledResourceStatesForBarrierPlanning();
	InitializeBarrierDependencies();

	LastResourceAccessTable lastResourceAccesses(m_plan.resourcePlanningStates.size());
	for (const FrameGraphPassIndex passIndex : m_plan.executionOrder)
	{
		BuildPassResourceBarriers(passIndex, lastResourceAccesses);
	}

	BuildFinalResourceBarriers(lastResourceAccesses);
}

void FrameGraphCompiler::InitializeBarrierDependencies() noexcept
{
	for (FrameGraphPassNode& passRecord : m_plan.passes)
	{
		passRecord.synchronizationDependencies = passRecord.dependsOn;
	}
}

void FrameGraphCompiler::BuildPassResourceBarriers(FrameGraphPassIndex passIndex, LastResourceAccessTable& lastResourceAccesses) noexcept
{
	FrameGraphPassNode& passRecord = m_plan.passes[passIndex];
	for (const PassResourceDeclaration& declaration : passRecord.declarations)
	{
		if (!declaration.handle.IsValid())
		{
			continue;
		}

		FrameGraphResourcePlanningState& compiledResource = GetResourcePlanningState(declaration.handle);
		LastResourceAccess& lastAccess = lastResourceAccesses[declaration.handle.index];
		BuildResourceBarrier(passIndex, passRecord, declaration, compiledResource, lastAccess);
	}
}

void FrameGraphCompiler::BuildResourceBarrier(
	FrameGraphPassIndex passIndex,
	FrameGraphPassNode& passRecord,
	const PassResourceDeclaration& declaration,
	FrameGraphResourcePlanningState& compiledResource,
	LastResourceAccess& lastAccess) noexcept
{
	BuildQueueOwnershipBarriers(passIndex, passRecord, declaration, compiledResource, lastAccess);
	BuildRequiredResourceBarriers(passRecord, declaration, compiledResource);

	lastAccess.Pass = passIndex;
	lastAccess.Queue = passRecord.queue;
}

void FrameGraphCompiler::BuildQueueOwnershipBarriers(
	FrameGraphPassIndex passIndex,
	FrameGraphPassNode& passRecord,
	const PassResourceDeclaration& declaration,
	FrameGraphResourcePlanningState& compiledResource,
	const LastResourceAccess& lastAccess) noexcept
{
	const bool bCrossesQueuePass = lastAccess.Pass != INVALID_FRAME_GRAPH_PASS_INDEX && lastAccess.Pass != passIndex;
	const bool bCrossesQueue = bCrossesQueuePass && (lastAccess.Queue != passRecord.queue);
	if (bCrossesQueue)
	{
		AddSynchronizationDependency(passRecord, lastAccess.Pass);
		if (compiledResource.currentState != ResourceState::Common && compiledResource.currentState != ResourceState::RayTracingAccelerationStructure)
		{
			m_plan.passes[lastAccess.Pass].compiledReleaseBarriers.push_back(
				FrameGraphBarrier{
					.handle = declaration.handle,
					.type = FrameGraphBarrier::Type::Transition,
					.before = compiledResource.currentState,
					.after = ResourceState::Common,
					.label = "QueueRelease"
				});
			compiledResource.currentState = ResourceState::Common;
		}

		return;
	}

	const bool bStartsOnNonGraphicsQueue = lastAccess.Pass == INVALID_FRAME_GRAPH_PASS_INDEX && passRecord.queue != ERhiQueueType::Graphics;
	if (bStartsOnNonGraphicsQueue && compiledResource.currentState != ResourceState::Common && compiledResource.currentState != ResourceState::RayTracingAccelerationStructure)
	{
		m_plan.initialBarriers.push_back(
			FrameGraphBarrier{
				.handle = declaration.handle,
				.type = FrameGraphBarrier::Type::Transition,
				.before = compiledResource.currentState,
				.after = ResourceState::Common,
				.label = "InitialQueueRelease"
			});

		compiledResource.currentState = ResourceState::Common;
	}
}

void FrameGraphCompiler::BuildRequiredResourceBarriers(FrameGraphPassNode& passRecord, const PassResourceDeclaration& declaration, FrameGraphResourcePlanningState& compiledResource) noexcept
{
	const auto& entry = m_resourceRegistry.GetResource(declaration.handle);
	const auto requiredState = InferRequiredResourceState(declaration, entry.metadata.kind);
	const bool bTransition = compiledResource.currentState != requiredState;
	if (bTransition)
	{
		passRecord.compiledBarriers.push_back(
			FrameGraphBarrier{.handle = declaration.handle, .type = FrameGraphBarrier::Type::Transition, .before = compiledResource.currentState, .after = requiredState, .label = declaration.label});
		compiledResource.currentState = requiredState;
		entry.runtimeState = requiredState;
	}

	const bool bRayTracing = UsesAccelerationStructure(declaration.usage) || UsesRayTracingShaderTable(declaration.usage);
	if (bRayTracing)
	{
		const bool bAccelerationBarrierMissing = compiledResource.bPendingAccelerationStructureBarrier
			&& !HasCompiledBarrier(passRecord, declaration.handle, FrameGraphBarrier::Type::AccelerationStructure);
		if (bAccelerationBarrierMissing)
		{
			passRecord.compiledBarriers.push_back(
				FrameGraphBarrier{.handle = declaration.handle, .type = FrameGraphBarrier::Type::AccelerationStructure, .before = requiredState, .after = requiredState, .label = declaration.label});
		}
		compiledResource.bPendingAccelerationStructureBarrier = declaration.usage == ResourceUsage::AccelerationStructureBuild;
		return;
	}
	if (bTransition)
	{
		return;
	}

	const bool bRequiresAccessBarrierUsage = requiredState == ResourceState::UnorderedAccess && WritesToUsage(declaration.usage);
	const bool bNeedsUavBarrier = bRequiresAccessBarrierUsage && (!HasCompiledBarrier(passRecord, declaration.handle, FrameGraphBarrier::Type::UnorderedAccess));

	if (bNeedsUavBarrier)
	{
		passRecord.compiledBarriers.push_back(
			FrameGraphBarrier{.handle = declaration.handle, .type = FrameGraphBarrier::Type::UnorderedAccess, .before = requiredState, .after = requiredState, .label = declaration.label});
	}
}

void FrameGraphCompiler::BuildFinalResourceBarriers(const LastResourceAccessTable& lastResourceAccesses) noexcept
{
	const auto& registered = m_resourceRegistry.GetResources();
	for (std::size_t index = 0; index < m_plan.resourcePlanningStates.size(); ++index)
	{
		auto& compiledResource = m_plan.resourcePlanningStates[index];
		const auto& resource = registered[index];
		const auto& entry = resource.metadata;
		const LastResourceAccess& lastAccess = lastResourceAccesses[index];
		if (lastAccess.Pass != INVALID_FRAME_GRAPH_PASS_INDEX && lastAccess.Queue != ERhiQueueType::Graphics && compiledResource.currentState != ResourceState::Common
			&& compiledResource.currentState != ResourceState::RayTracingAccelerationStructure)
		{
			m_plan.passes[lastAccess.Pass].compiledReleaseBarriers.push_back(
				FrameGraphBarrier{
					.handle = entry.handle,
					.type = FrameGraphBarrier::Type::Transition,
					.before = compiledResource.currentState,
					.after = ResourceState::Common,
					.label = "FinalQueueRelease"
				});
			compiledResource.currentState = ResourceState::Common;
			resource.runtimeState = ResourceState::Common;
		}

		// Cached transient resources also cross the frame boundary. Release their
		// last non-graphics use before a graphics frame-begin transition can run.
		const bool bLiveAcrossFrames = entry.ownership != FrameGraphResourceOwnership::Transient || entry.kind == FrameGraphResourceKind::DepthStencil;
		if (entry.finalState == ResourceState::Undefined || !bLiveAcrossFrames)
		{
			continue;
		}

		if (compiledResource.currentState == entry.finalState)
		{
			continue;
		}

		m_plan.finalBarriers.push_back(
			FrameGraphBarrier{
				.handle = entry.handle,
				.type = FrameGraphBarrier::Type::Transition,
				.before = compiledResource.currentState,
				.after = entry.finalState,
				.label = "FinalState"
			});

		compiledResource.currentState = entry.finalState;
		resource.runtimeState = entry.finalState;
	}
}

bool FrameGraphCompiler::HasCompiledBarrier(const FrameGraphPassNode& passRecord, FrameGraphResourceHandle handle, FrameGraphBarrier::Type type) noexcept
{
	return std::find_if(
			passRecord.compiledBarriers.begin(),
			passRecord.compiledBarriers.end(),
			[handle, type](const FrameGraphBarrier& barrier) { return barrier.handle == handle && barrier.type == type; })
		!= passRecord.compiledBarriers.end();
}
