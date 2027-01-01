// The GPU object behind a frame-graph resource and the views passes bind it through.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"

#include <cstdint>

class RhiDescriptorAllocator;

struct FrameGraphResourceViewRequirements
{
	bool bRenderTarget = false;
	bool bShaderRead = false;
	bool bUnorderedAccess = false;
};

struct FrameGraphPhysicalResource
{
	RhiResourceHandle Resource = {};
	RhiResourceViewHandle RenderTargetView = {};
	RhiResourceViewHandle DepthStencilView = {};
	RhiResourceViewHandle ShaderResourceView = {};
	RhiResourceViewHandle UnorderedAccessView = {};

	// False when whoever registered the resource supplied the view and keeps owning it.
	bool bOwnsShaderResourceView = false;

	void EnsureTextureViews(PixelFormat format, bool bDepthStencil, FrameGraphResourceViewRequirements requirements, RhiDescriptorAllocator& descriptors);
	void EnsureBufferViews(std::uint64_t sizeInBytes, std::uint32_t strideInBytes, FrameGraphResourceViewRequirements requirements, RhiDescriptorAllocator& descriptors);
	void ReleaseViews(RhiDescriptorAllocator& descriptors) noexcept;
};
