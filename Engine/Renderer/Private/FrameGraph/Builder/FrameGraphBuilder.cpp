#include "PCH.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"

#include <algorithm>

FrameGraphBuilder::FrameGraphBuilder(FrameGraph& frameGraph, const RenderPassRuntimeCache& renderPassRuntimeCache) noexcept :
	m_frameGraph(frameGraph),
	m_renderPassRuntimeCache(renderPassRuntimeCache)
{
}

void FrameGraphBuilder::AddPass(std::string_view name, EFrameGraphPassKind kind, FrameGraph::SetupCallback setup, FrameGraph::ExecuteCallback execute, EFrameGraphQueuePreference queuePreference)
{
	m_frameGraph.AddPass(name, kind, queuePreference, std::move(setup), std::move(execute));
}

FrameGraphTextureHandle FrameGraphBuilder::ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	return m_frameGraph.ImportBackBuffer(desc, initialState);
}

FrameGraphTextureHandle FrameGraphBuilder::ReservePersistentTexture(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	return m_frameGraph.ReservePersistentTexture(desc, initialState);
}

FrameGraphTextureHandle FrameGraphBuilder::CreateTexture(const FrameGraphTextureDesc& desc) noexcept
{
	return m_frameGraph.CreateTexture(desc);
}

FrameGraphTextureHistory FrameGraphBuilder::CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept
{
	return m_frameGraph.CreateTextureHistory(desc);
}

FrameGraphBufferHandle FrameGraphBuilder::ReservePersistentBuffer(const FrameGraphBufferDesc& desc, ResourceState initialState) noexcept
{
	return m_frameGraph.ReservePersistentBuffer(desc, initialState);
}

FrameGraphBufferHandle FrameGraphBuilder::CreateBuffer(const FrameGraphBufferDesc& desc) noexcept
{
	return m_frameGraph.CreateBuffer(desc);
}

FrameGraphAccelerationStructureHandle FrameGraphBuilder::ReservePersistentAccelerationStructure(std::string_view name, ResourceState initialState) noexcept
{
	return m_frameGraph.ReservePersistentAccelerationStructure(name, initialState);
}

void FrameGraphBuilder::ExportTexture(FrameGraphTextureHandle handle, std::string_view name) noexcept
{
	m_frameGraph.ExportTexture(handle, name);
}

ShaderRenderTarget FrameGraphBuilder::CreateRenderTarget(FrameGraphTextureHandle handle, FrameGraphAttachmentLoadAction load, FrameGraphAttachmentStoreAction store) const noexcept
{
	ShaderRenderTarget result;
	result = FrameGraphAttachmentBinding{.Handle = handle, .Load = load, .Store = store};
	return result;
}

ShaderDepthTarget FrameGraphBuilder::CreateDepthTarget(FrameGraphTextureHandle handle, FrameGraphAttachmentLoadAction load, FrameGraphAttachmentStoreAction store, FrameGraphDepthStencilAccess access)
const noexcept
{
	ShaderDepthTarget result;
	result = FrameGraphAttachmentBinding{.Handle = handle, .Load = load, .Store = store, .DepthStencilAccess = access};
	return result;
}

std::string FrameGraphBuilder::BuildRayTracingShaderTableKey(std::string_view label, const RayTracingPassPipelineRuntime& runtime, std::uint64_t recordLayoutGeneration)
{
	const std::string pipelineIdentity = std::to_string(reinterpret_cast<std::uintptr_t>(&runtime.Pipeline));
	const std::string shaderGeneration = std::to_string(runtime.Generation);
	const std::string layoutGeneration = std::to_string(recordLayoutGeneration);
	return std::string(label) + "." + pipelineIdentity + "." + shaderGeneration + "." + layoutGeneration;
}
