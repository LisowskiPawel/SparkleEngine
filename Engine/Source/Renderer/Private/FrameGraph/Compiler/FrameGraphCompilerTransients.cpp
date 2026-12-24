#include "PCH.h"
#include "FrameGraph/Compiler/FrameGraphCompiler.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <algorithm>
#include <tuple>

static bool CanSharePhysicalBlock(const FrameGraphTransientResourcePlan& owner, const FrameGraphTransientResourcePlan& next) noexcept
{
	const bool bFits = owner.allocation.sizeInBytes >= next.allocation.sizeInBytes && owner.allocation.alignment == next.allocation.alignment;
	const bool bSameTexture = owner.allocation.textureResourceDesc == next.allocation.textureResourceDesc && owner.allocation.optimizedClearValue == next.allocation.optimizedClearValue;
	const bool bSameBuffer = owner.allocation.bufferResourceDesc == next.allocation.bufferResourceDesc && owner.allocation.pool == next.allocation.pool;
	const bool bSameLayout = bSameTexture && bSameBuffer;
	return bFits && bSameLayout && owner.lastPosition < next.firstPosition;
}

void FrameGraphCompiler::BuildTransientResourceLifetimes() noexcept
{
	for (std::uint32_t position = 0; position < m_plan.executionOrder.size(); ++position)
	{
		for (const PassResourceDeclaration& declaration : m_plan.passes[m_plan.executionOrder[position]].declarations)
		{
			if (FrameGraphTransientResourcePlan* transient = FindTransientResourcePlan(declaration.handle))
			{
				transient->firstPosition = (std::min)(transient->firstPosition, position);
				transient->lastPosition = position;
			}
		}
	}
	std::erase_if(m_plan.transients, [](const FrameGraphTransientResourcePlan& transient) noexcept { return transient.firstPosition == INVALID_FRAME_GRAPH_PASS_INDEX; });

	for (const FrameGraphResourceHandle texture : m_plan.exportedTextures)
	{
		if (FrameGraphTransientResourcePlan* transient = FindTransientResourcePlan(texture))
		{
			transient->lastPosition = static_cast<std::uint32_t>(m_plan.executionOrder.size() - 1);
		}
	}
}

struct TransientBlockOwners final
{
	const FrameGraphTransientResourcePlan* First;
	const FrameGraphTransientResourcePlan* Last;
};

void FrameGraphCompiler::PlanTransientAliasing() noexcept
{
	std::vector<FrameGraphTransientResourcePlan*> assignmentOrder;
	assignmentOrder.reserve(m_plan.transients.size());
	for (FrameGraphTransientResourcePlan& transientPlan : m_plan.transients)
	{
		assignmentOrder.push_back(&transientPlan);
	}

	std::ranges::sort(
		assignmentOrder,
		{},
		[](const FrameGraphTransientResourcePlan* transient) { return std::tuple(transient->allocation.pool, transient->firstPosition, transient->allocation.handle.index); });

	const auto buildBarrier = [this](const FrameGraphTransientResourcePlan& previous, const FrameGraphTransientResourcePlan& next)
	{
		return FrameGraphAliasingBarrier{
			.physicalBlockIndex = next.allocation.physicalBlockIndex,
			.beforeHandle = previous.allocation.handle,
			.afterHandle = next.allocation.handle,
			.executeBeforePass = m_plan.executionOrder[previous.lastPosition]
		};
	};

	std::vector<TransientBlockOwners> blocks;
	for (auto* transientPlan : assignmentOrder)
	{
		const auto block = std::ranges::find_if(blocks, [transientPlan](const TransientBlockOwners& owners) { return CanSharePhysicalBlock(*owners.Last, *transientPlan); });
		transientPlan->allocation.physicalBlockIndex = static_cast<std::uint32_t>(block - blocks.begin());
		if (block == blocks.end())
		{
			blocks.push_back({transientPlan, transientPlan});
			continue;
		}

		const auto passIndex = m_plan.executionOrder[transientPlan->firstPosition];
		m_plan.passes[passIndex].transientAliasingBarriers.push_back(buildBarrier(*block->Last, *transientPlan));
		block->Last = transientPlan;
	}
	for (const TransientBlockOwners& block : blocks)
	{
		if (block.First != block.Last)
		{
			m_plan.initialTransientAliasingBarriers.push_back(buildBarrier(*block.Last, *block.First));
		}
	}
	for (FrameGraphPassNode& passRecord : m_plan.passes)
	{
		std::ranges::sort(passRecord.transientAliasingBarriers, {}, &FrameGraphAliasingBarrier::physicalBlockIndex);
	}
}
