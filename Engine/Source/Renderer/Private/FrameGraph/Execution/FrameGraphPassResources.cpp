// What a pass sees of the frame's resources while it records: views to bind, attachments to begin, textures to copy.

#include "FrameGraph/Execution/FrameGraphPassResources.h"

#include "FrameGraph/Resources/FrameGraphResource.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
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
	assert(handle.Index < m_resources.size() && "Frame graph resource handle does not belong to this frame.");
	return m_resources[handle.Index];
}

RhiGpuDescriptorHandle FrameGraphPassResources::ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept
{
	const RhiResourceViewHandle view = GetResource(handle).Access.ShaderResourceView;
	assert(view && "The pass did not declare that it reads this resource.");
	auto shaderResourceView = m_dynamicRhi.GetDescriptorAllocator().GetResourceViewGpuHandle(view);
	return shaderResourceView;
}

RhiGpuDescriptorHandle FrameGraphPassResources::ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept
{
	const RhiResourceViewHandle view = GetResource(handle).Access.UnorderedAccessView;
	assert(view && "The pass did not declare unordered access to this resource.");
	auto unorderedAccessView = m_dynamicRhi.GetDescriptorAllocator().GetResourceViewGpuHandle(view);
	return unorderedAccessView;
}

NativeTextureViewInfo FrameGraphPassResources::ResolveNativeTextureView(FrameGraphTextureHandle handle, RhiResourceState state) const noexcept
{
	assert(state == RhiResourceState::UnorderedAccess || state == RhiResourceState::ShaderResource);
	const FrameGraphPhysicalResource& access = GetResource(handle).Access;
	const RhiResourceViewHandle view = state == RhiResourceState::UnorderedAccess ? access.UnorderedAccessView : access.ShaderResourceView;
	auto nativeTextureView = m_dynamicRhi.GetNativeTextureViewInfo(view, access.Resource, state);
	return nativeTextureView;
}

void FrameGraphPassResources::BeginRasterPass(RhiCommandList& commandList, const FrameGraphRenderTargetBindings& attachments) const noexcept
{
	const RhiDescriptorAllocator& descriptors = m_dynamicRhi.GetDescriptorAllocator();
	std::array<RhiRasterColorAttachment, 8> colors{};
	for (std::uint32_t index = 0; index < attachments.ColorCount; ++index)
	{
		const FrameGraphAttachmentBinding& attachment = attachments.Colors[index];
		const FrameGraphResource& resource = GetResource(attachment.Handle);
		assert(resource.Access.RenderTargetView);
		colors[index] = {.View = descriptors.GetResourceViewCpuHandle(resource.Access.RenderTargetView), .Format = resource.TextureDesc.Format};

		const bool bIsClear = attachment.Load == FrameGraphAttachmentLoadAction::Clear;
		if (bIsClear)
		{
			colors[index].Clear = RhiClearColorView(resource.TextureDesc.ClearColor);
		}
	}

	RhiRasterDepthStencilAttachment depthStencil;
	if (attachments.bHasDepthStencil)
	{
		const FrameGraphResource& resource = GetResource(attachments.DepthStencil.Handle);
		assert(resource.Access.DepthStencilView);
		depthStencil = {.View = descriptors.GetResourceViewCpuHandle(resource.Access.DepthStencilView), .Format = resource.TextureDesc.Format};

		const bool bClearNow = attachments.DepthStencil.Load == FrameGraphAttachmentLoadAction::Clear;
		if (bClearNow)
		{
			depthStencil.ClearDepth = DepthConvention::ClearDepth;
		}
	}

	commandList.BeginRasterPass(std::span(colors).first(attachments.ColorCount), depthStencil);
}

void FrameGraphPassResources::CopyTexture(RhiCommandList& commandList, FrameGraphTextureHandle destination, FrameGraphTextureHandle source) const noexcept
{
	commandList.CopyResource(GetResource(destination).Access.Resource, GetResource(source).Access.Resource);
}

void FrameGraphPassResources::BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept
{
	m_dynamicRhi.GetDescriptorAllocator().BindGlobalDescriptorState(commandList);
}
