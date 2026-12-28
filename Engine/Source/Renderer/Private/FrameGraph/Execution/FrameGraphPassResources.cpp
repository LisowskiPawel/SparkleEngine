// What a pass sees of the frame's resources while it records: views to bind, attachments to begin, textures to copy.

#include "FrameGraph/Execution/FrameGraphPassResources.h"

#include "FrameGraph/Resources/FrameGraphResource.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "View/DepthConvention.h"

#include <array>
#include <cassert>

FrameGraphPassResources::FrameGraphPassResources(std::span<const FrameGraphResource> resources, DynamicRhi& dynamicRhi) noexcept :
	m_resources(resources),
	m_dynamicRhi(dynamicRhi)
{
}

const FrameGraphResource& FrameGraphPassResources::GetResource(FrameGraphResourceHandle handle) const noexcept
{
	assert(handle.index < m_resources.size() && "Frame graph resource handle does not belong to this frame.");
	return m_resources[handle.index];
}

RhiGpuDescriptorHandle FrameGraphPassResources::ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept
{
	const RhiResourceViewHandle view = GetResource(handle).access.shaderResourceView;
	assert(view && "The pass did not declare that it reads this resource.");
	return m_dynamicRhi.GetDescriptorService().GetResourceViewGpuHandle(view);
}

RhiGpuDescriptorHandle FrameGraphPassResources::ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept
{
	const RhiResourceViewHandle view = GetResource(handle).access.unorderedAccessView;
	assert(view && "The pass did not declare unordered access to this resource.");
	return m_dynamicRhi.GetDescriptorService().GetResourceViewGpuHandle(view);
}

NativeTextureViewInfo FrameGraphPassResources::ResolveNativeTextureView(FrameGraphTextureHandle handle, RhiResourceState state) const noexcept
{
	assert(state == RhiResourceState::UnorderedAccess || state == RhiResourceState::ShaderResource);
	const FrameGraphPhysicalResource& access = GetResource(handle).access;
	const RhiResourceViewHandle view = state == RhiResourceState::UnorderedAccess ? access.unorderedAccessView : access.shaderResourceView;
	return m_dynamicRhi.GetNativeTextureViewInfo(view, access.resource, state);
}

void FrameGraphPassResources::BeginRasterPass(RhiCommandList& commandList, const FrameGraphRenderTargetBindings& attachments) const noexcept
{
	const RhiDescriptorService& descriptors = m_dynamicRhi.GetDescriptorService();
	std::array<RhiRasterColorAttachment, 8> colors{};
	for (std::uint32_t index = 0; index < attachments.ColorCount; ++index)
	{
		const FrameGraphAttachmentBinding& attachment = attachments.Colors[index];
		const FrameGraphResource& resource = GetResource(attachment.Handle);
		assert(resource.access.renderTargetView);
		colors[index] = {.View = descriptors.GetResourceViewCpuHandle(resource.access.renderTargetView), .Format = resource.textureDesc.format};
		if (attachment.Load == FrameGraphAttachmentLoadAction::Clear)
		{
			colors[index].Clear = RhiClearColorView(resource.textureDesc.clearColor);
		}
	}

	RhiRasterDepthStencilAttachment depthStencil;
	if (attachments.bHasDepthStencil)
	{
		const FrameGraphResource& resource = GetResource(attachments.DepthStencil.Handle);
		assert(resource.access.depthStencilView);
		depthStencil = {.View = descriptors.GetResourceViewCpuHandle(resource.access.depthStencilView), .Format = resource.textureDesc.format};
		if (attachments.DepthStencil.Load == FrameGraphAttachmentLoadAction::Clear)
		{
			depthStencil.ClearDepth = DepthConvention::ClearDepth;
		}
	}
	commandList.BeginRasterPass(std::span(colors).first(attachments.ColorCount), depthStencil);
}

void FrameGraphPassResources::CopyTexture(RhiCommandList& commandList, FrameGraphTextureHandle destination, FrameGraphTextureHandle source) const noexcept
{
	commandList.CopyResource(GetResource(destination).access.resource, GetResource(source).access.resource);
}

void FrameGraphPassResources::BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept
{
	m_dynamicRhi.GetDescriptorService().BindGlobalDescriptorState(commandList);
}
