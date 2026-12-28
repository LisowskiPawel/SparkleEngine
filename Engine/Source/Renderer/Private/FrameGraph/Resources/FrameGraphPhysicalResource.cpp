// The GPU object behind a frame-graph resource and the views passes bind it through.

#include "FrameGraph/Resources/FrameGraphPhysicalResource.h"

#include "RHI/Public/Descriptors/RhiDescriptorService.h"

#include <utility>

static bool EnsureView(RhiResourceViewHandle& view, bool bRequired, const RhiResourceViewDesc& desc, RhiDescriptorService& descriptors)
{
	if (!bRequired || view)
	{
		return false;
	}
	view = descriptors.CreateResourceView(desc);
	return static_cast<bool>(view);
}

void FrameGraphPhysicalResource::EnsureTextureViews(PixelFormat format, bool bDepthStencil, FrameGraphResourceViewRequirements requirements, RhiDescriptorService& descriptors)
{
	EnsureView(depthStencilView, bDepthStencil, RhiResourceViewDesc::DepthStencil(resource, format), descriptors);
	EnsureView(renderTargetView, requirements.bRenderTarget, RhiResourceViewDesc::RenderTarget(resource, format), descriptors);
	EnsureView(unorderedAccessView, requirements.bUnorderedAccess, RhiResourceViewDesc::TextureUnorderedAccess(resource, format), descriptors);
	bOwnsShaderResourceView |= EnsureView(shaderResourceView, requirements.bShaderRead, RhiResourceViewDesc::TextureShaderResource(resource, format), descriptors);
}

void FrameGraphPhysicalResource::EnsureBufferViews(std::uint64_t sizeInBytes, std::uint32_t strideInBytes, FrameGraphResourceViewRequirements requirements, RhiDescriptorService& descriptors)
{
	EnsureView(unorderedAccessView, requirements.bUnorderedAccess, RhiResourceViewDesc::BufferUnorderedAccess(resource, sizeInBytes, strideInBytes), descriptors);
	bOwnsShaderResourceView |= EnsureView(shaderResourceView, requirements.bShaderRead, RhiResourceViewDesc::BufferShaderResource(resource, sizeInBytes, strideInBytes), descriptors);
}

void FrameGraphPhysicalResource::ReleaseViews(RhiDescriptorService& descriptors) noexcept
{
	descriptors.ReleaseResourceView(std::exchange(renderTargetView, {}));
	descriptors.ReleaseResourceView(std::exchange(depthStencilView, {}));
	if (bOwnsShaderResourceView)
	{
		descriptors.ReleaseResourceView(shaderResourceView);
	}
	shaderResourceView = {};
	bOwnsShaderResourceView = false;
	descriptors.ReleaseResourceView(std::exchange(unorderedAccessView, {}));
}
