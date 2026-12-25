#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

#include "RHI/Public/Config/DepthConvention.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"

#include <array>
#include <cassert>

FrameGraphPassResources::FrameGraphPassResources(const FrameGraph& frameGraph) noexcept :
	m_frameGraph(frameGraph)
{
}

void FrameGraphPassResources::BeginRasterPass(RhiCommandList& commandList, const FrameGraphRenderTargetBindings& rasterPass) const noexcept
{
	assert(rasterPass.ColorCount > 0 && rasterPass.ColorCount <= rasterPass.Colors.size());
	std::array<RhiRasterColorAttachment, 8> colors{};
	for (std::uint32_t index = 0; index < rasterPass.ColorCount; ++index)
	{
		const auto& color = rasterPass.Colors[index];
		const auto resource = color.Handle;
		const auto& desc = m_frameGraph.m_resourceRegistry.GetMetadata(resource).textureDesc;
		colors[index] = {.View = ResolveRenderTargetView(resource), .Format = desc.format};
		if (color.Load == FrameGraphAttachmentLoadAction::Clear)
		{
			colors[index].Clear = RhiClearColorView(desc.clearColor);
		}
	}

	RhiRasterDepthStencilAttachment depthStencil;
	if (rasterPass.bHasDepthStencil)
	{
		const auto resource = rasterPass.DepthStencil.Handle;
		const auto& desc = m_frameGraph.m_resourceRegistry.GetMetadata(resource).textureDesc;
		depthStencil = {.View = ResolveDepthStencilView(resource), .Format = desc.format};
		if (rasterPass.DepthStencil.Load == FrameGraphAttachmentLoadAction::Clear)
		{
			depthStencil.ClearDepth = DepthConvention::ClearDepth;
		}
	}
	commandList.BeginRasterPass(std::span(colors).first(rasterPass.ColorCount), depthStencil);
}

NativeTextureViewInfo FrameGraphPassResources::ResolveNativeTextureView(FrameGraphTextureHandle handle, RhiResourceState state) const noexcept
{
	const FrameGraphResourceHandle resourceHandle = handle;
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(resourceHandle);
	const auto& metadata = entry.metadata;
	const auto& access = entry.access;
	RhiResourceViewHandle view = {};
	switch (state)
	{
		case RhiResourceState::DepthRead:
		case RhiResourceState::DepthWrite:
			view = access.depthStencilView;
			break;

		case RhiResourceState::UnorderedAccess:
			view = access.unorderedAccessView;
			break;

		case RhiResourceState::RenderTarget:
			view = access.renderTargetView;
			break;

		case RhiResourceState::ShaderResource:
		case RhiResourceState::CopySource:
		case RhiResourceState::Common:
		default:
			view = access.shaderResourceView;
			break;
	}

	if (!view && metadata.kind == FrameGraphResourceKind::DepthStencil)
	{
		view = access.depthStencilView;
	}
	if (!view && metadata.kind == FrameGraphResourceKind::ColorRenderTarget)
	{
		view = access.shaderResourceView ? access.shaderResourceView : access.renderTargetView;
	}
	if (!view)
	{
		return {};
	}

	const RhiResourceHandle resource = m_frameGraph.ResolveResource(resourceHandle);
	NativeTextureViewInfo nativeView = m_frameGraph.m_rhi.GetNativeTextureViewInfo(view, resource, state);
	if (nativeView.Width == 0u || nativeView.Height == 0u)
	{
		nativeView.Width = metadata.textureDesc.width;
		nativeView.Height = metadata.textureDesc.height;
	}
	return nativeView;
}

RhiGpuDescriptorHandle FrameGraphPassResources::ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept
{
	return m_frameGraph.ResolveShaderResourceView(handle);
}

RhiResourceHandle FrameGraphPassResources::ResolveAccelerationStructure(FrameGraphResourceHandle handle) const noexcept
{
	assert(m_frameGraph.m_resourceRegistry.GetResource(handle).metadata.kind == FrameGraphResourceKind::AccelerationStructure);
	return m_frameGraph.ResolveResource(handle);
}

void FrameGraphPassResources::BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept
{
	GetDynamicRhi().GetDescriptorService().BindGlobalDescriptorState(commandList);
}

DynamicRhi& FrameGraphPassResources::GetDynamicRhi() const noexcept
{
	return m_frameGraph.m_rhi;
}

RhiCpuDescriptorHandle FrameGraphPassResources::ResolveRenderTargetView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind == FrameGraphResourceKind::BackBuffer || entry.metadata.kind == FrameGraphResourceKind::ColorRenderTarget);
	if (entry.metadata.kind == FrameGraphResourceKind::BackBuffer)
	{
		return m_frameGraph.m_rhi.GetPresentationService().GetBackBufferRenderTargetView();
	}

	assert(entry.access.renderTargetView);
	return m_frameGraph.m_rhi.GetDescriptorService().GetResourceViewCpuHandle(entry.access.renderTargetView);
}

RhiCpuDescriptorHandle FrameGraphPassResources::ResolveDepthStencilView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind == FrameGraphResourceKind::DepthStencil);
	assert(entry.access.depthStencilView);
	return m_frameGraph.m_rhi.GetDescriptorService().GetResourceViewCpuHandle(entry.access.depthStencilView);
}

RhiGpuDescriptorHandle FrameGraphPassResources::ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind != FrameGraphResourceKind::BackBuffer);
	assert(entry.metadata.kind != FrameGraphResourceKind::DepthStencil);
	assert(entry.access.unorderedAccessView);
	return m_frameGraph.m_rhi.GetDescriptorService().GetResourceViewGpuHandle(entry.access.unorderedAccessView);
}

void FrameGraphPassResources::CopyTexture(RhiCommandList& commandList, FrameGraphTextureHandle destinationHandle, FrameGraphTextureHandle sourceHandle) const noexcept
{
	assert(IsFrameGraphTexture(m_frameGraph.m_resourceRegistry.GetMetadata(destinationHandle).kind));
	assert(IsFrameGraphTexture(m_frameGraph.m_resourceRegistry.GetMetadata(sourceHandle).kind));

	const RhiResourceHandle destinationResource = m_frameGraph.ResolveResource(destinationHandle);
	const RhiResourceHandle sourceResource = m_frameGraph.ResolveResource(sourceHandle);
	assert(destinationResource);
	assert(sourceResource);
	commandList.CopyResource(destinationResource, sourceResource);
}
