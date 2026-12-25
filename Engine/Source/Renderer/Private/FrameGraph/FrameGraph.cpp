#include "FrameGraph/FrameGraph.h"

#include "FrameGraph/Compiler/FrameGraphCompiler.h"
#include "FrameGraph/Execution/FrameGraphExecutor.h"
#include "FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "RHI/Public/Commands/RhiCommandListExecutor.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Device/DynamicRhi.h"

FrameGraph::FrameGraph(DynamicRhi& rhi, const PipelineStateCache& pipelineStateCache) :
	m_rhi(rhi),
	m_pipelineStateCache(pipelineStateCache),
	m_transientAllocator(std::make_unique<FrameGraphTransientAllocator>(rhi))
{
}

FrameGraph::~FrameGraph()
{
	m_transientAllocator->Reset();
	for (const FrameGraphResourceRegistry::Entry& entry : m_resourceRegistry.GetResources())
	{
		if (entry.metadata.ownership == FrameGraphResourceOwnership::External)
		{
			ReleaseResourceViews(entry.metadata.handle);
		}
	}
	for (TextureHistoryRecord& history : m_textureHistories)
	{
		history.ReleaseSlots(m_rhi.GetResourceService());
	}
}

void FrameGraph::BeginFrame()
{
	// Recording has joined before the next frame; GPU-owned resources remain in this graph generation.
	m_compiledPlan = {};
	m_allocatedParameterInstances.clear();
}

void FrameGraph::Compile()
{
	PrepareGraphResources();
	FrameGraphCompiler compiler(m_compiledPlan, m_resourceRegistry, m_rhi.GetCapabilities().Queues);
	compiler.CompileResourcePlan();
	if (m_transientAllocator->Prepare(m_compiledPlan.transients))
	{
		// Barrier planning must use the initial states of replacement GPU resources.
		for (const FrameGraphTransientResourcePlan& transient : m_compiledPlan.transients)
		{
			m_resourceRegistry.GetResource(transient.allocation.handle).runtimeState = transient.allocation.initialState;
		}
	}
	compiler.CompileExecutionPlan();

	for (const FrameGraphPassNode& pass : m_compiledPlan.passes)
	{
		if (pass.bAlive && pass.prepare)
		{
			pass.prepare();
		}
	}
}

void FrameGraph::Execute(RhiCommandListExecutor& submissionService, enki::TaskScheduler* frameScheduler)
{
	for (std::size_t index = 0; index < m_compiledPlan.transients.size(); ++index)
	{
		const FrameGraphResourceRegistry::Entry& entry = m_resourceRegistry.GetResource(m_compiledPlan.transients[index].allocation.handle);
		entry.access = m_transientAllocator->Materialize(index, entry.metadata);
	}

	submissionService.PrepareCommandRecording();
	RhiCommandList& initialGraphicsCommandList = submissionService.GetCurrentGraphicsCommandList();
	EmitTransientAliasingBarriers(initialGraphicsCommandList, "FrameBegin", m_compiledPlan.initialTransientAliasingBarriers);
	EmitCompiledBarriers(initialGraphicsCommandList, "FrameBegin", m_compiledPlan.initialBarriers);

	FrameGraphExecutor submissionExecutor(*this, m_compiledPlan, submissionService, frameScheduler);
	RhiCommandList& finalCommandList = submissionExecutor.Execute(initialGraphicsCommandList);
	EmitCompiledBarriers(finalCommandList, "FrameEnd", m_compiledPlan.finalBarriers);
	CommitTextureHistories();
}

void FrameGraph::ExportTexture(FrameGraphTextureHandle handle)
{
	m_compiledPlan.exportedTextures.push_back(handle);
}

PixelFormat FrameGraph::GetTextureFormat(FrameGraphTextureHandle handle) const noexcept
{
	return m_resourceRegistry.GetMetadata(handle).textureDesc.format;
}

RhiResourceState FrameGraph::GetTrackedResourceState(FrameGraphResourceHandle handle) const noexcept
{
	return m_resourceRegistry.GetResource(handle).runtimeState;
}

void FrameGraph::UpdateTrackedResourceState(FrameGraphResourceHandle handle, RhiResourceState currentState) noexcept
{
	m_resourceRegistry.GetResource(handle).runtimeState = currentState;
}
