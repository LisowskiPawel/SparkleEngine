// Describes how a shader or an attachment sees a part of a resource.

#include "RHI/Public/Resources/RhiResourceView.h"

RhiResourceViewDesc RhiResourceViewDesc::TextureShaderResource(RhiResourceHandle resource, PixelFormat format, RhiTextureViewRange range, RhiTextureDimension dimension) noexcept
{
	auto textureShaderResource = RhiResourceViewDesc{.Kind = RhiResourceViewKind::TextureShaderResource, .Resource = resource, .Format = format, .Texture = range, .TextureDimension = dimension};
	return textureShaderResource;
}

RhiResourceViewDesc RhiResourceViewDesc::TextureUnorderedAccess(RhiResourceHandle resource, PixelFormat format) noexcept
{
	auto textureUnorderedAccess = RhiResourceViewDesc{.Kind = RhiResourceViewKind::TextureUnorderedAccess, .Resource = resource, .Format = format};
	return textureUnorderedAccess;
}

RhiResourceViewDesc RhiResourceViewDesc::RenderTarget(RhiResourceHandle resource, PixelFormat format) noexcept
{
	auto renderTarget = RhiResourceViewDesc{.Kind = RhiResourceViewKind::RenderTarget, .Resource = resource, .Format = format};
	return renderTarget;
}

RhiResourceViewDesc RhiResourceViewDesc::DepthStencil(RhiResourceHandle resource, PixelFormat format) noexcept
{
	auto depthStencil = RhiResourceViewDesc{.Kind = RhiResourceViewKind::DepthStencil, .Resource = resource, .Format = format};
	return depthStencil;
}

RhiResourceViewDesc RhiResourceViewDesc::BufferShaderResource(RhiResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes, std::uint64_t offsetInBytes) noexcept
{
	auto bufferShaderResource = RhiResourceViewDesc{
		.Kind = RhiResourceViewKind::BufferShaderResource,
		.Resource = resource,
		.Buffer = RhiBufferViewRange{.OffsetInBytes = offsetInBytes, .SizeInBytes = sizeInBytes, .StrideInBytes = strideInBytes}};
	return bufferShaderResource;
}

RhiResourceViewDesc RhiResourceViewDesc::BufferUnorderedAccess(RhiResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes, std::uint64_t offsetInBytes) noexcept
{
	auto bufferUnorderedAccess = RhiResourceViewDesc{
		.Kind = RhiResourceViewKind::BufferUnorderedAccess,
		.Resource = resource,
		.Buffer = RhiBufferViewRange{.OffsetInBytes = offsetInBytes, .SizeInBytes = sizeInBytes, .StrideInBytes = strideInBytes}};
	return bufferUnorderedAccess;
}
