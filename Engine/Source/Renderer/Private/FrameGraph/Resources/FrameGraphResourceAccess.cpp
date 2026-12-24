#include "FrameGraph/FrameGraphResourceAccess.h"
#include "FrameGraph/FrameGraphResourceTypes.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"

#include <utility>

void FrameGraphResourceAccess::EnsureViews(const FrameGraphResourceMetadata& metadata, FrameGraphResourceViewRequirements requirements, RhiDescriptorService& descriptors)
{
	const bool bDepthStencil = metadata.kind == FrameGraphResourceKind::DepthStencil;
	const bool bBuffer = metadata.kind == FrameGraphResourceKind::Buffer;
	const PixelFormat format = metadata.textureDesc.format;
	if (bDepthStencil && !depthStencilView)
	{
		depthStencilView = descriptors.CreateResourceView(RhiResourceViewDesc::DepthStencil(resource, format));
	}
	if (requirements.bRenderTarget && !renderTargetView)
	{
		renderTargetView = descriptors.CreateResourceView(RhiResourceViewDesc::RenderTarget(resource, format));
	}
	if (requirements.bShaderRead && !shaderResourceView)
	{
		const RhiResourceViewDesc view = bBuffer
			? RhiResourceViewDesc::BufferShaderResource(resource, metadata.bufferDesc.sizeInBytes, metadata.bufferDesc.strideInBytes)
			: RhiResourceViewDesc::TextureShaderResource(resource, format);
		shaderResourceView = descriptors.CreateResourceView(view);
		bOwnsShaderResourceView = static_cast<bool>(shaderResourceView);
	}
	if (requirements.bUnorderedAccess && !unorderedAccessView)
	{
		const RhiResourceViewDesc view = bBuffer
			? RhiResourceViewDesc::BufferUnorderedAccess(resource, metadata.bufferDesc.sizeInBytes, metadata.bufferDesc.strideInBytes)
			: RhiResourceViewDesc::TextureUnorderedAccess(resource, format);
		unorderedAccessView = descriptors.CreateResourceView(view);
	}
}

void FrameGraphResourceAccess::ReleaseViews(RhiDescriptorService& descriptors) noexcept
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
