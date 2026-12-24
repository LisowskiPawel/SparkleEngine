#include "FrameGraph/Execution/FrameGraphResourceCommands.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

#include "Config/DepthConvention.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Commands/RenderCommandList.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Interop/RhiInteropService.h"

#include <array>
#include <cassert>

FrameGraphResourceCommands::FrameGraphResourceCommands(const FrameGraph& frameGraph) noexcept :
    m_frameGraph(frameGraph)
{
}

void FrameGraphResourceCommands::BeginRasterPass(RenderCommandList& commandList, const FrameGraphRasterPass& rasterPass) const noexcept
{
	assert(rasterPass.ColorCount > 0 && rasterPass.ColorCount <= rasterPass.Colors.size());
	std::array<RhiRasterColorAttachment, 8> colors{};
	for (std::uint32_t index = 0; index < rasterPass.ColorCount; ++index)
	{
		const auto& color = rasterPass.Colors[index];
		const auto resource = color.Handle.GetResourceHandle();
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
		const auto resource = rasterPass.DepthStencil.Handle.GetResourceHandle();
		const auto& desc = m_frameGraph.m_resourceRegistry.GetMetadata(resource).textureDesc;
		depthStencil = {.View = ResolveDepthStencilView(resource), .Format = desc.format};
		if (rasterPass.DepthStencil.Load == FrameGraphAttachmentLoadAction::Clear)
		{
			depthStencil.ClearDepth = DepthConvention::ClearDepth;
		}
	}
	commandList.BeginRasterPass(std::span(colors).first(rasterPass.ColorCount), depthStencil);
}

NativeTextureViewInfo FrameGraphResourceCommands::ResolveNativeTextureView(FrameGraphTextureHandle handle, ResourceState state, const RhiNativeInteropRequest& request) const noexcept
{
	const FrameGraphResourceHandle resourceHandle = handle.GetResourceHandle();
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(resourceHandle);
	const auto& metadata = entry.metadata;
	const auto& access = entry.access;
	RhiResourceViewHandle view = {};
	switch (state)
	{
		case ResourceState::DepthRead:
		case ResourceState::DepthWrite:
			view = access.depthStencilView;
			break;

		case ResourceState::UnorderedAccess:
			view = access.unorderedAccessView;
			break;

		case ResourceState::RenderTarget:
			view = access.renderTargetView;
			break;

		case ResourceState::ShaderResource:
		case ResourceState::CopySource:
		case ResourceState::Common:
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
	NativeTextureViewInfo nativeView = m_frameGraph.m_renderHardwareInterface.GetInteropService().GetNativeTextureViewInfo(view, resource, state, request);
	if (nativeView.Width == 0u || nativeView.Height == 0u)
	{
		nativeView.Width = metadata.textureDesc.width;
		nativeView.Height = metadata.textureDesc.height;
	}
	return nativeView;
}

RhiGpuDescriptorHandle FrameGraphResourceCommands::ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept
{
	return m_frameGraph.ResolveShaderResourceView(handle);
}

RhiResourceHandle FrameGraphResourceCommands::ResolveAccelerationStructure(FrameGraphResourceHandle handle) const noexcept
{
	assert(m_frameGraph.m_resourceRegistry.GetResource(handle).metadata.kind == FrameGraphResourceKind::AccelerationStructure);
	return m_frameGraph.ResolveResource(handle);
}

void FrameGraphResourceCommands::BindGlobalDescriptorState(RenderCommandList& commandList) const noexcept
{
	GetRenderHardwareInterface().GetDescriptorService().BindGlobalDescriptorState(commandList);
}

RenderHardwareInterface& FrameGraphResourceCommands::GetRenderHardwareInterface() const noexcept
{
	return m_frameGraph.m_renderHardwareInterface;
}

RhiCpuDescriptorHandle FrameGraphResourceCommands::ResolveRenderTargetView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind == FrameGraphResourceKind::BackBuffer || entry.metadata.kind == FrameGraphResourceKind::ColorRenderTarget);
	if (entry.metadata.kind == FrameGraphResourceKind::BackBuffer)
	{
		return m_frameGraph.m_renderHardwareInterface.GetPresentationService().GetBackBufferRenderTargetView();
	}

	assert(entry.access.renderTargetView);
	return m_frameGraph.m_renderHardwareInterface.GetDescriptorService().GetResourceViewCpuHandle(entry.access.renderTargetView);
}

RhiCpuDescriptorHandle FrameGraphResourceCommands::ResolveDepthStencilView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind == FrameGraphResourceKind::DepthStencil);
	assert(entry.access.depthStencilView);
	return m_frameGraph.m_renderHardwareInterface.GetDescriptorService().GetResourceViewCpuHandle(entry.access.depthStencilView);
}

RhiGpuDescriptorHandle FrameGraphResourceCommands::ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_frameGraph.m_resourceRegistry.GetResource(handle);
	assert(entry.metadata.kind != FrameGraphResourceKind::BackBuffer);
	assert(entry.metadata.kind != FrameGraphResourceKind::DepthStencil);
	assert(entry.access.unorderedAccessView);
	return m_frameGraph.m_renderHardwareInterface.GetDescriptorService().GetResourceViewGpuHandle(entry.access.unorderedAccessView);
}

void FrameGraphResourceCommands::CopyTexture(RenderCommandList& commandList, FrameGraphTextureHandle destinationHandle, FrameGraphTextureHandle sourceHandle) const noexcept
{
	assert(IsFrameGraphTexture(m_frameGraph.m_resourceRegistry.GetMetadata(destinationHandle.GetResourceHandle()).kind));
	assert(IsFrameGraphTexture(m_frameGraph.m_resourceRegistry.GetMetadata(sourceHandle.GetResourceHandle()).kind));

	const RhiResourceHandle destinationResource = m_frameGraph.ResolveResource(destinationHandle);
	const RhiResourceHandle sourceResource = m_frameGraph.ResolveResource(sourceHandle);
	assert(destinationResource);
	assert(sourceResource);
	commandList.CopyResource(destinationResource, sourceResource);
}
