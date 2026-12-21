#include "PCH.h"
#include "FrameGraphCompiler.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <algorithm>
#include <cassert>

static bool AreClearValuesEqual(const RhiOptimizedClearValue& lhs, const RhiOptimizedClearValue& rhs, FrameGraphResourceKind kind) noexcept
{
	if (lhs.ValueType != rhs.ValueType || lhs.Format != rhs.Format)
	{
		return false;
	}

	if (kind == FrameGraphResourceKind::DepthStencil)
	{
		return lhs.Depth == rhs.Depth && lhs.Stencil == rhs.Stencil;
	}

	if (kind == FrameGraphResourceKind::Buffer)
	{
		return true;
	}

	for (std::size_t colorIndex = 0; colorIndex < 4; ++colorIndex)
	{
		if (lhs.Color[colorIndex] != rhs.Color[colorIndex])
		{
			return false;
		}
	}

	return true;
}

static bool CanSharePhysicalBlock(const FrameGraphTransientResourcePlan& currentOwner, const FrameGraphTransientResourcePlan& transientPlan) noexcept
{
	const auto& ownerPhysicalPlan = currentOwner.physicalAllocation;
	const auto& physicalPlan = transientPlan.physicalAllocation;
	if (ownerPhysicalPlan.pool != physicalPlan.pool)
	{
		return false;
	}

	if (currentOwner.lifetime.lastExecutionIndex == INVALID_FRAME_GRAPH_PASS_INDEX || transientPlan.lifetime.firstExecutionIndex == INVALID_FRAME_GRAPH_PASS_INDEX)
	{
		return false;
	}

	if (currentOwner.lifetime.lastExecutionIndex >= transientPlan.lifetime.firstExecutionIndex)
	{
		return false;
	}

	if (ownerPhysicalPlan.alignment != physicalPlan.alignment || ownerPhysicalPlan.sizeInBytes < physicalPlan.sizeInBytes || ownerPhysicalPlan.memoryBlockOffset != physicalPlan.memoryBlockOffset)
	{
		return false;
	}

	if (ownerPhysicalPlan.pool == RhiTransientAllocationPool::Buffer)
	{
		if (ownerPhysicalPlan.bufferResourceDesc != physicalPlan.bufferResourceDesc)
		{
			return false;
		}
	}
	else if (ownerPhysicalPlan.textureResourceDesc != physicalPlan.textureResourceDesc)
	{
		return false;
	}

	if (ownerPhysicalPlan.bHasOptimizedClearValue != physicalPlan.bHasOptimizedClearValue)
	{
		return false;
	}

	const bool bOptimizedClearValueMismatch = ownerPhysicalPlan.bHasOptimizedClearValue
		&& !AreClearValuesEqual(ownerPhysicalPlan.optimizedClearValue, physicalPlan.optimizedClearValue, transientPlan.kind);

	if (bOptimizedClearValueMismatch)
	{
		return false;
	}

	return true;
}

void FrameGraphCompiler::BuildTransientResourceLifetimes() noexcept
{
	for (FrameGraphTransientResourcePlan& transientPlan : m_plan.transients)
	{
		transientPlan.lifetime = {};
	}

	for (std::size_t executionIndex = 0; executionIndex < m_plan.executionOrder.size(); ++executionIndex)
	{
		const FrameGraphPassIndex passIndex = m_plan.executionOrder[executionIndex];
		const FrameGraphPassNode& passRecord = m_plan.passes[passIndex];

		for (const PassResourceDeclaration& declaration : passRecord.declarations)
		{
			if (!declaration.handle.IsValid())
			{
				continue;
			}

			FrameGraphTransientResourcePlan* transientPlan = FindTransientResourcePlan(declaration.handle);
			if (transientPlan == nullptr)
			{
				continue;
			}

			const auto& metadata = m_resourceRegistry.GetMetadata(declaration.handle);
			assert(metadata.ownership == FrameGraphResourceOwnership::Transient);

			FrameGraphTransientLifetime& lifetime = transientPlan->lifetime;
			const FrameGraphPassIndex passPosition = static_cast<FrameGraphPassIndex>(executionIndex);
			if (lifetime.firstExecutionIndex == INVALID_FRAME_GRAPH_PASS_INDEX)
			{
				lifetime.firstExecutionIndex = passPosition;
			}
			lifetime.lastExecutionIndex = passPosition;
			lifetime.RequireViewsForState(InferRequiredResourceState(declaration, metadata.kind));
		}
	}

	for (const FrameGraphProductRoot& productRoot : m_plan.productRoots)
	{
		FrameGraphTransientResourcePlan* transientPlan = FindTransientResourcePlan(productRoot.handle);
		if (transientPlan == nullptr || transientPlan->lifetime.firstExecutionIndex == INVALID_FRAME_GRAPH_PASS_INDEX)
		{
			continue;
		}

		transientPlan->lifetime.RequireViewsForState(productRoot.requiredState);
		transientPlan->lifetime.lastExecutionIndex = static_cast<FrameGraphPassIndex>(m_plan.executionOrder.size() - 1);
	}

	std::erase_if(
		m_plan.transients,
		[](const FrameGraphTransientResourcePlan& transientPlan) noexcept { return transientPlan.lifetime.firstExecutionIndex == INVALID_FRAME_GRAPH_PASS_INDEX; });

	for (const FrameGraphTransientResourcePlan& transientPlan : m_plan.transients)
	{
		assert(transientPlan.handle.IsValid());
		assert(transientPlan.lifetime.firstExecutionIndex != INVALID_FRAME_GRAPH_PASS_INDEX);
		assert(transientPlan.lifetime.lastExecutionIndex != INVALID_FRAME_GRAPH_PASS_INDEX);
		assert(transientPlan.lifetime.firstExecutionIndex <= transientPlan.lifetime.lastExecutionIndex);
		assert(transientPlan.lifetime.lastExecutionIndex < m_plan.executionOrder.size());
	}
}

struct TransientBlockOwners final
{
	const FrameGraphTransientResourcePlan* First;
	const FrameGraphTransientResourcePlan* Last;
};

void FrameGraphCompiler::PlanTransientAliasing() noexcept
{
	for (FrameGraphPassNode& passRecord : m_plan.passes)
	{
		passRecord.transientAliasingBarriers.clear();
	}
	m_plan.initialTransientAliasingBarriers.clear();

	std::vector<FrameGraphTransientResourcePlan*> assignmentOrder;
	assignmentOrder.reserve(m_plan.transients.size());
	for (FrameGraphTransientResourcePlan& transientPlan : m_plan.transients)
	{
		assignmentOrder.push_back(&transientPlan);
	}

	std::sort(
		assignmentOrder.begin(),
		assignmentOrder.end(),
		[](const FrameGraphTransientResourcePlan* lhs, const FrameGraphTransientResourcePlan* rhs)
		{
			if (lhs->physicalAllocation.pool != rhs->physicalAllocation.pool)
			{
				return lhs->physicalAllocation.pool < rhs->physicalAllocation.pool;
			}

			if (lhs->lifetime.firstExecutionIndex != rhs->lifetime.firstExecutionIndex)
			{
				return lhs->lifetime.firstExecutionIndex < rhs->lifetime.firstExecutionIndex;
			}

			return lhs->handle.index < rhs->handle.index;
		});

	const auto buildBarrier = [this](const FrameGraphTransientResourcePlan& previous, const FrameGraphTransientResourcePlan& next)
	{
		return FrameGraphAliasingBarrier{
			.physicalBlockIndex = next.physicalAllocation.physicalBlockIndex,
			.beforeHandle = previous.handle,
			.afterHandle = next.handle,
			.executeBeforePass = m_plan.executionOrder[previous.lifetime.lastExecutionIndex]
		};
	};

	std::vector<TransientBlockOwners> blocks;
	for (auto* transientPlan : assignmentOrder)
	{
		const auto block = std::ranges::find_if(blocks, [transientPlan](const TransientBlockOwners& owners) { return CanSharePhysicalBlock(*owners.Last, *transientPlan); });
		transientPlan->physicalAllocation.physicalBlockIndex = static_cast<std::uint32_t>(block - blocks.begin());
		if (block == blocks.end())
		{
			blocks.push_back({transientPlan, transientPlan});
			continue;
		}

		const auto passIndex = m_plan.executionOrder[transientPlan->lifetime.firstExecutionIndex];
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
