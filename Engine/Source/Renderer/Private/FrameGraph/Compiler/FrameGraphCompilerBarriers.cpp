// Turns the passes a frame declared into an execution plan: which run, on which queue, behind which barriers, and in which command list.

#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include "FrameGraph/Resources/FrameGraphResource.h"

FrameGraphCompiler::ResourceUse& FrameGraphCompiler::GetUse(FrameGraphResourceHandle handle)
{
	const FrameGraphResource& resource = m_resources[handle.Index];
	auto& use = m_uses.try_emplace(resource.Access.Resource.Value, ResourceUse{.State = resource.InitialState}).first->second;
	return use;
}

static void AddTransition(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, RhiResourceState& current, RhiResourceState after)
{
	const bool bCurrentDiffers = current != after;
	if (bCurrentDiffers)
	{
		barriers.push_back({.Handle = handle, .Before = current, .After = after});
		current = after;
	}
}

// Another queue can only acquire a resource from the common state. Acceleration structures never leave their own state.
static void ReleaseToCommonState(std::vector<FrameGraphBarrier>& barriers, FrameGraphResourceHandle handle, RhiResourceState& current)
{
	const bool bNotRayTracingAccelerationStructure = current != RhiResourceState::RayTracingAccelerationStructure;
	if (bNotRayTracingAccelerationStructure)
	{
		AddTransition(barriers, handle, current, RhiResourceState::Common);
	}
}

// Each use waits for the one before it when that ran on another queue, which orders every use of a resource across queues.
void FrameGraphCompiler::AcquireOnQueue(FrameGraphPassIndex passIndex, FrameGraphResourceHandle handle, ResourceUse& use)
{
	FrameGraphPass& pass = m_plan.Passes[passIndex];
	const bool bHasLastPass = static_cast<bool>(use.LastPass);
	if (!bHasLastPass)
	{
		const bool bNotGraphics = pass.Queue != RhiQueueType::Graphics;
		if (bNotGraphics)
		{
			ReleaseToCommonState(m_plan.InitialBarriers, handle, use.State);
		}
	}
	else
	{
		FrameGraphPass& lastPass = m_plan.Passes[*use.LastPass];
		const bool bQueueDiffers = lastPass.Queue != pass.Queue;
		if (bQueueDiffers)
		{
			pass.WaitForPasses.push_back(*use.LastPass);
			ReleaseToCommonState(lastPass.BarriersAfter, handle, use.State);
		}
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
		const bool bNeedsBarrier = bSameStateWrite && bFirstUseInPass;
		if (bNeedsBarrier)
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
		const bool bMissingFound = found == m_uses.end();
		if (bMissingFound)
		{
			continue;
		}

		// Pooled resources cross the frame boundary too: the next frame's first barrier may run on the graphics queue.
		ResourceUse& use = found->second;
		FrameGraphPass& lastPass = m_plan.Passes[*use.LastPass];
		const bool bNotGraphics = lastPass.Queue != RhiQueueType::Graphics;
		if (bNotGraphics)
		{
			ReleaseToCommonState(lastPass.BarriersAfter, handle, use.State);
		}

		const bool bRestoresInitialState = resource.RestoresInitialState();
		if (bRestoresInitialState)
		{
			AddTransition(m_plan.FinalBarriers, handle, use.State, resource.InitialState);
		}

		const bool bHasPooled = resource.Pooled != nullptr;
		if (bHasPooled)
		{
			resource.Pooled->SetState(use.State);
		}
	}
}
