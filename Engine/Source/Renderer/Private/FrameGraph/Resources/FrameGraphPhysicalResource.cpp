// The GPU object behind a frame-graph resource and the views passes bind it through.

#include "FrameGraph/Resources/FrameGraphPhysicalResource.h"

#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"

#include <utility>

static bool EnsureView(RhiResourceViewHandle& view, bool bRequired, const RhiResourceViewDesc& desc, RhiDescriptorAllocator& descriptors)
{
	const bool bSkipBinding = !bRequired || view;
	if (bSkipBinding)
	{
		return false;
	}

	view = descriptors.CreateResourceView(desc);
	const bool bHasResource = static_cast<bool>(view);
	return bHasResource;
}

void FrameGraphPhysicalResource::EnsureTextureViews(PixelFormat format, bool bDepthStencil, FrameGraphResourceViewRequirements requirements, RhiDescriptorAllocator& descriptors)
{
	const auto depthStencilDesc = RhiResourceViewDesc::DepthStencil(Resource, format);
	EnsureView(DepthStencilView, bDepthStencil, depthStencilDesc, descriptors);

	const auto renderTargetDesc = RhiResourceViewDesc::RenderTarget(Resource, format);
	EnsureView(RenderTargetView, requirements.bRenderTarget, renderTargetDesc, descriptors);

	const auto textureUnorderedAccessDesc = RhiResourceViewDesc::TextureUnorderedAccess(Resource, format);
	EnsureView(UnorderedAccessView, requirements.bUnorderedAccess, textureUnorderedAccessDesc, descriptors);

	const auto textureShaderResourceDesc = RhiResourceViewDesc::TextureShaderResource(Resource, format);
	bOwnsShaderResourceView |= EnsureView(ShaderResourceView, requirements.bShaderRead, textureShaderResourceDesc, descriptors);
}

void FrameGraphPhysicalResource::EnsureBufferViews(std::uint64_t sizeInBytes, std::uint32_t strideInBytes, FrameGraphResourceViewRequirements requirements, RhiDescriptorAllocator& descriptors)
{
	const auto bufferUnorderedAccessDesc = RhiResourceViewDesc::BufferUnorderedAccess(Resource, sizeInBytes, strideInBytes);
	EnsureView(UnorderedAccessView, requirements.bUnorderedAccess, bufferUnorderedAccessDesc, descriptors);

	const auto bufferShaderResourceDesc = RhiResourceViewDesc::BufferShaderResource(Resource, sizeInBytes, strideInBytes);
	bOwnsShaderResourceView |= EnsureView(ShaderResourceView, requirements.bShaderRead, bufferShaderResourceDesc, descriptors);
}

void FrameGraphPhysicalResource::ReleaseViews(RhiDescriptorAllocator& descriptors) noexcept
{
	const auto renderTarget = std::exchange(RenderTargetView, {});
	descriptors.ReleaseResourceView(renderTarget);

	const auto depthStencil = std::exchange(DepthStencilView, {});
	descriptors.ReleaseResourceView(depthStencil);
	if (bOwnsShaderResourceView)
	{
		descriptors.ReleaseResourceView(ShaderResourceView);
	}

	ShaderResourceView = {};
	bOwnsShaderResourceView = false;

	const auto unorderedAccess = std::exchange(UnorderedAccessView, {});
	descriptors.ReleaseResourceView(unorderedAccess);
}
