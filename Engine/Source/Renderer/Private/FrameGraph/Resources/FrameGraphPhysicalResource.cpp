#include "FrameGraph/Resources/FrameGraphPhysicalResource.h"
#include "FrameGraph/FrameGraphResourceTypes.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"

#include <utility>

void FrameGraphPhysicalResource::EnsureViews(const FrameGraphResourceMetadata& metadata, FrameGraphResourceViewRequirements requirements, RhiDescriptorService& descriptors)
{
	const bool bDepthStencil = metadata.kind == FrameGraphResourceKind::DepthStencil;
	const bool bBuffer = metadata.kind == FrameGraphResourceKind::Buffer;
	const PixelFormat format = metadata.textureDesc.format;
	if (bDepthStencil && !depthStencilView)
	{
		const RhiResourceViewDesc view = RhiResourceViewDesc::DepthStencil(resource, format);
		depthStencilView = descriptors.CreateResourceView(view);
	}
	if (requirements.bRenderTarget && !renderTargetView)
	{
		const RhiResourceViewDesc view = RhiResourceViewDesc::RenderTarget(resource, format);
		renderTargetView = descriptors.CreateResourceView(view);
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
