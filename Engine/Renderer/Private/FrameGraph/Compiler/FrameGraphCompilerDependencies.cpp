#include "PCH.h"
#include "FrameGraphCompiler.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <cassert>
#include <ranges>
#include <vector>

void FrameGraphCompiler::BuildResourceDependencies() noexcept
{
	std::vector<FrameGraphPassIndex> seenByPass(m_plan.passes.size(), INVALID_FRAME_GRAPH_PASS_INDEX);
	for (FrameGraphPassNode& pass : m_plan.passes)
	{
		const auto addDependency = [&](FrameGraphPassIndex dependency)
		{
			if (dependency == INVALID_FRAME_GRAPH_PASS_INDEX || dependency == pass.index)
			{
				return;
			}
			assert(dependency < pass.index);
			if (seenByPass[dependency] != pass.index)
			{
				seenByPass[dependency] = pass.index;
				pass.dependsOn.push_back(dependency);
			}
		};

		for (const PassResourceDeclaration& declaration : pass.declarations)
		{
			if (!declaration.handle.IsValid())
			{
				continue;
			}
			const bool bWrites = WritesToUsage(declaration.usage);
			if (!bWrites && !ReadsFromUsage(declaration.usage))
			{
				assert(false);
				continue;
			}

			auto& resource = GetResourcePlanningState(declaration.handle);
			addDependency(resource.lastWriterPass);
			auto& readers = resource.readersSinceLastWrite;
			if (bWrites)
			{
				for (const auto reader : readers)
				{
					addDependency(reader);
				}
				readers.clear();
				resource.lastWriterPass = pass.index;
				pass.bWritesBackBuffer |= m_resourceRegistry.GetMetadata(declaration.handle).kind == FrameGraphResourceKind::BackBuffer;
			}
			else if (readers.empty() || readers.back() != pass.index)
			{
				readers.push_back(pass.index);
			}
		}
		pass.bAlive = pass.bWritesBackBuffer;
	}
}

void FrameGraphCompiler::MarkLivePasses() noexcept
{
	for (const FrameGraphProductRoot& product : m_plan.productRoots)
	{
		if (!product.handle.IsValid())
		{
			continue;
		}
		const auto writer = GetResourcePlanningState(product.handle).lastWriterPass;
		if (writer != INVALID_FRAME_GRAPH_PASS_INDEX)
		{
			m_plan.passes[writer].bAlive = true;
		}
	}

	// Resource dependencies always point to earlier declarations.
	for (const FrameGraphPassNode& pass : m_plan.passes | std::views::reverse)
	{
		if (pass.bAlive)
		{
			for (const auto dependency : pass.dependsOn)
			{
				m_plan.passes[dependency].bAlive = true;
			}
		}
	}
}

void FrameGraphCompiler::BuildTopologicalExecutionOrder() noexcept
{
	auto& order = m_plan.executionOrder;
	order.reserve(m_plan.passes.size());
	std::vector<std::uint32_t> remainingInDegree(m_plan.passes.size());
	for (const FrameGraphPassNode& pass : m_plan.passes)
	{
		if (!pass.bAlive)
		{
			continue;
		}
		remainingInDegree[pass.index] = static_cast<std::uint32_t>(pass.dependsOn.size());
		if (pass.dependsOn.empty())
		{
			order.push_back(pass.index);
		}
		for (const auto dependency : pass.dependsOn)
		{
			m_plan.passes[dependency].successors.push_back(pass.index);
		}
	}

	// Appending newly ready passes makes this both the traversal queue and the execution order.
	for (std::size_t executionIndex = 0; executionIndex < order.size(); ++executionIndex)
	{
		for (const auto successor : m_plan.passes[order[executionIndex]].successors)
		{
			assert(remainingInDegree[successor] > 0);
			if (--remainingInDegree[successor] == 0)
			{
				order.push_back(successor);
			}
		}
	}
	assert(order.size() == static_cast<std::size_t>(std::ranges::count_if(m_plan.passes, &FrameGraphPassNode::bAlive)));
}
