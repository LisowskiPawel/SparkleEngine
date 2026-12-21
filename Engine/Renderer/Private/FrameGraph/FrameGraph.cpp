#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include "Renderer/Private/FrameGraph/Compiler/FrameGraphCompiler.h"
#include "Renderer/Private/FrameGraph/Resources/FrameGraphTransientAllocator.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

FrameGraph::AllocatedParameterInstanceBase::~AllocatedParameterInstanceBase() noexcept = default;

FrameGraph::FrameGraph(RenderHardwareInterface& renderHardwareInterface, Window& window) :
	m_renderHardwareInterface(renderHardwareInterface),
	m_window(window),
	m_transientAllocator(std::make_unique<FrameGraphTransientAllocator>(renderHardwareInterface))
{
}

FrameGraph::~FrameGraph()
{
	m_transientAllocator->Reset();

	ReleaseExternalResourceViews();
	ReleaseTextureHistories();
}

const FrameGraphPlan& FrameGraph::Compile()
{
	PrepareTextureHistories(m_compiledPlan);
	BuildResourceMaterializationPlan(m_compiledPlan);

	CompileFramePlan();

	return m_compiledPlan;
}

void FrameGraph::CompileFramePlan()
{
	const RhiQueueCapabilities queueCapabilities = m_renderHardwareInterface.GetCapabilities().Queues;
	FrameGraphCompiler compiler(m_compiledPlan, m_resourceRegistry, queueCapabilities);

	compiler.CompileResourcePlan();
	PrepareTransientAllocations(m_compiledPlan.transients);
	compiler.CompileExecutionPlan();

	m_submissionBatchTokens.resize(m_compiledPlan.submissionBatches.size());
}

void FrameGraph::ExportTexture(FrameGraphTextureHandle handle, std::string_view name) noexcept
{
	const FrameGraphResourceHandle resourceHandle = handle.GetResourceHandle();
	if (!m_resourceRegistry.IsRegistered(resourceHandle))
	{
		return;
	}

	m_productRoots.push_back(FrameGraphProductRoot{.handle = resourceHandle, .name = std::string(name)});
}

PixelFormat FrameGraph::GetTextureFormat(FrameGraphTextureHandle handle) const noexcept
{
	const FrameGraphResourceHandle resourceHandle = handle.GetResourceHandle();
	if (!m_resourceRegistry.IsRegistered(resourceHandle))
	{
		return PixelFormat::Unknown;
	}

	return m_resourceRegistry.GetMetadata(resourceHandle).textureDesc.format;
}

ResourceState FrameGraph::GetTrackedResourceState(FrameGraphResourceHandle handle) const noexcept
{
	if (!m_resourceRegistry.IsRegistered(handle))
	{
		return ResourceState::Common;
	}

	return m_resourceRegistry.GetResource(handle).runtimeState;
}

void FrameGraph::UpdateTrackedResourceState(FrameGraphResourceHandle handle, ResourceState currentState) const noexcept
{
	if (!m_resourceRegistry.IsRegistered(handle))
	{
		return;
	}

	m_resourceRegistry.GetResource(handle).runtimeState = currentState;
}
