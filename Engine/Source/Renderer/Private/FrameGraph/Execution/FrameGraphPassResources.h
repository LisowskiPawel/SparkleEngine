// What a pass sees of the frame's resources while it records: views to bind, attachments to begin, textures to copy.

#pragma once

#include "FrameGraph/FrameGraphRenderTargetBindings.h"
#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <span>

class DynamicRhi;
class RhiCommandList;
struct FrameGraphResource;
struct NativeTextureViewInfo;

class FrameGraphPassResources final
{
public:
	FrameGraphPassResources(std::span<const FrameGraphResource> resources, DynamicRhi& dynamicRhi) noexcept;

	const FrameGraphResource& GetResource(FrameGraphResourceHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept;

	// For a library that works on native textures. The state is one the pass declared: unordered access or shader resource.
	NativeTextureViewInfo ResolveNativeTextureView(FrameGraphTextureHandle handle, RhiResourceState state) const noexcept;
	void BeginRasterPass(RhiCommandList& commandList, const FrameGraphRenderTargetBindings& attachments) const noexcept;
	void CopyTexture(RhiCommandList& commandList, FrameGraphTextureHandle destination, FrameGraphTextureHandle source) const noexcept;
	void BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept;

private:
	std::span<const FrameGraphResource> m_resources;
	DynamicRhi& m_dynamicRhi;
};
