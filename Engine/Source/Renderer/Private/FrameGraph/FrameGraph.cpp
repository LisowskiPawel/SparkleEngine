// One frame of rendering as a graph: passes declare what they create, read and write, then the graph executes them once.

#include "FrameGraph/FrameGraph.h"

#include "FrameGraph/Compiler/FrameGraphCompiler.h"
#include "FrameGraph/Execution/FrameGraphExecutor.h"
#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Device/DynamicRhi.h"

#include <cassert>

FrameGraph::FrameGraph(DynamicRhi& dynamicRhi, PipelineStateCache& pipelineStateCache, TransientResourcePool& transientResourcePool) :
	m_dynamicRhi(dynamicRhi),
	m_pipelineStateCache(pipelineStateCache),
	m_transientResourcePool(transientResourcePool)
{
}

// Views of pooled textures live as long as their texture; views made for registered resources last one frame.
FrameGraph::~FrameGraph()
{
	for (FrameGraphResource& resource : m_resources)
	{
		const bool bRestoresInitialState = resource.RestoresInitialState();
		if (bRestoresInitialState)
		{
			auto& descriptorAllocator = m_dynamicRhi.GetDescriptorAllocator();
			resource.Access.ReleaseViews(descriptorAllocator);
		}
	}
}

void FrameGraph::Execute(RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks)
{
	const std::vector<FrameGraphResourceViewRequirements> views = CollectViewRequirements();
	FrameGraphCompiler compiler(m_plan, m_resources, m_dynamicRhi.GetCapabilities().Queues);
	compiler.CompilePasses();
	AllocateTransientResources(views);

	for (std::size_t index = 0; index < m_resources.size(); ++index)
	{
		const bool bHasExternal = static_cast<bool>(m_resources[index].bExternal);
		if (bHasExternal)
		{
			EnsureExternalViews(m_resources[index], views[index]);
		}
	}

	compiler.CompileSubmission();

	const FrameGraphPassResources passResources(m_resources, m_dynamicRhi);
	FrameGraphExecutor executor(passResources, m_plan, commandListExecutor, tasks);
	executor.Execute();

	for (const FrameGraphResource& resource : m_resources)
	{
		const bool bHasExtractionTarget = resource.ExtractionTarget != nullptr;
		if (bHasExtractionTarget)
		{
			assert(resource.PoolReference && "An extracted texture must be written by a pass of this frame.");
			*resource.ExtractionTarget = resource.PoolReference;
		}
	}
}
