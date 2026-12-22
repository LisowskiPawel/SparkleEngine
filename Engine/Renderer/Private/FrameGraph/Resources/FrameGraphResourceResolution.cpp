#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <cassert>

RhiGpuDescriptorHandle FrameGraph::ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind != FrameGraphResourceKind::BackBuffer);
	assert(entry.access.shaderResourceView);
	return m_renderHardwareInterface.GetDescriptorService().GetResourceViewGpuHandle(entry.access.shaderResourceView);
}

RhiResourceHandle FrameGraph::ResolveResource(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_resourceRegistry.GetResource(handle);
	if (!entry.access.resource && entry.metadata.kind == FrameGraphResourceKind::BackBuffer)
	{
		return m_renderHardwareInterface.GetPresentationService().GetBackBufferResource();
	}
	return entry.access.resource;
}

RhiResourceHandle FrameGraph::ResolveResource(FrameGraphTextureHandle handle) const noexcept
{
	return ResolveResource(handle.GetResourceHandle());
}

RhiGpuDescriptorHandle FrameGraph::ResolveShaderResourceView(FrameGraphTextureHandle handle) const noexcept
{
	return ResolveShaderResourceView(handle.GetResourceHandle());
}
