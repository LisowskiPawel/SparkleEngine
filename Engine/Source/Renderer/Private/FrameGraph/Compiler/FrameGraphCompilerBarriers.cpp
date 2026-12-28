// Turns the passes a frame declared into an execution plan: which run, on which queue, behind which barriers, and in which command list.

#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include "FrameGraph/Resources/FrameGraphResource.h"

FrameGraphCompiler::ResourceUse& FrameGraphCompiler::GetUse(FrameGraphResourceHandle handle)
{
	const FrameGraphResource& resource = m_resources[handle.Index];
	return m_uses.try_emplace(resource.Access.Resource.Value, ResourceUse{.State = resource.InitialState}).first->second;
}

static void AddTransition(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, RhiResourceState& current, RhiResourceState after)
{
	if (current != after)
	{
		barriers.push_back({.Handle = handle, .Before = current, .After = after});
		current = after;
	}
}

// Another queue can only acquire a resource from the common state. Acceleration structures never leave their own state.
static void ReleaseToCommonState(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, RhiResourceState& current)
{
	if (current != RhiResourceState::RayTracingAccelerationStructure)
	{
		AddTransition(barriers, handle, current, RhiResourceState::Common);
	}
}

// Each use waits for the one before it when that ran on another queue, which orders every use of a resource across queues.
void FrameGraphCompiler::AcquireOnQueue(FrameGraphPassIndex passIndex, FrameGraphResourceHandle handle, ResourceUse& use)
{
	FrameGraphPass& pass = m_plan.Passes[passIndex];
	if (!use.LastPass)
	{
		if (pass.Queue != RhiQueueType::Graphics)
		{
			ReleaseToCommonState(m_plan.InitialBarriers, handle, use.State);
		}
	}
	else if (FrameGraphPass& lastPass = m_plan.Passes[*use.LastPass]; lastPass.Queue != pass.Queue)
	{
		pass.WaitForPasses.push_back(*use.LastPass);
		ReleaseToCommonState(lastPass.BarriersAfter, handle, use.State);
	}
}

void FrameGraphCompiler::BuildPassBarriers(FrameGraphPassIndex passIndex)
{
	FrameGraphPass& pass = m_plan.Passes[passIndex];
	for (const PassResourceDeclaration& declaration : pass.Declarations)
	{
		ResourceUse& use = GetUse(declaration.Handle);
		AcquireOnQueue(passIndex, declaration.Handle, use);

		const RhiResourceState required = GetRequiredState(declaration.Usage);
		const bool bFirstUseInPass = use.LastPass != passIndex;
		const bool bOrdersWrites = required == RhiResourceState::UnorderedAccess || use.bBuiltByLastPass;
		const bool bSameStateWrite = use.State == required && bOrdersWrites;
		if (bSameStateWrite && bFirstUseInPass)
		{
			pass.BarriersBefore.push_back({.Handle = declaration.Handle, .Before = required, .After = required});
		}
		AddTransition(pass.BarriersBefore, declaration.Handle, use.State, required);
		use.LastPass = passIndex;
		use.bBuiltByLastPass = declaration.Usage == ResourceUsage::AccelerationStructureBuild;
	}
}

void FrameGraphCompiler::BuildFinalBarriers()
{
	for (std::uint32_t index = 0; index < m_resources.size(); ++index)
	{
		const FrameGraphResource& resource = m_resources[index];
		const FrameGraphResourceHandle handle{index};
		const auto found = m_uses.find(resource.Access.Resource.Value);
		if (found == m_uses.end())
		{
			continue;
		}
		// Pooled resources cross the frame boundary too: the next frame's first barrier may run on the graphics queue.
		ResourceUse& use = found->second;
		FrameGraphPass& lastPass = m_plan.Passes[*use.LastPass];
		if (lastPass.Queue != RhiQueueType::Graphics)
		{
			ReleaseToCommonState(lastPass.BarriersAfter, handle, use.State);
		}
		if (resource.RestoresInitialState())
		{
			AddTransition(m_plan.FinalBarriers, handle, use.State, resource.InitialState);
		}
		if (resource.Pooled != nullptr)
		{
			resource.Pooled->SetState(use.State);
		}
	}
}
