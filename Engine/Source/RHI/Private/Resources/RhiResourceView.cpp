// Describes how a shader or an attachment sees a part of a resource.

#include "RHI/Public/Resources/RhiResourceView.h"

RhiResourceViewDesc RhiResourceViewDesc::TextureShaderResource(RhiResourceHandle resource, PixelFormat format, RhiTextureViewRange range, RhiTextureDimension dimension) noexcept
{
	return RhiResourceViewDesc{.Kind = RhiResourceViewKind::TextureShaderResource, .Resource = resource, .Format = format, .Texture = range, .TextureDimension = dimension};
}

RhiResourceViewDesc RhiResourceViewDesc::TextureUnorderedAccess(RhiResourceHandle resource, PixelFormat format) noexcept
{
	return RhiResourceViewDesc{.Kind = RhiResourceViewKind::TextureUnorderedAccess, .Resource = resource, .Format = format};
}

RhiResourceViewDesc RhiResourceViewDesc::RenderTarget(RhiResourceHandle resource, PixelFormat format) noexcept
{
	return RhiResourceViewDesc{.Kind = RhiResourceViewKind::RenderTarget, .Resource = resource, .Format = format};
}

RhiResourceViewDesc RhiResourceViewDesc::DepthStencil(RhiResourceHandle resource, PixelFormat format) noexcept
{
	return RhiResourceViewDesc{.Kind = RhiResourceViewKind::DepthStencil, .Resource = resource, .Format = format};
}

RhiResourceViewDesc RhiResourceViewDesc::BufferShaderResource(RhiResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes, std::uint64_t offsetInBytes) noexcept
{
	return RhiResourceViewDesc{
		.Kind = RhiResourceViewKind::BufferShaderResource,
		.Resource = resource,
		.Buffer = RhiBufferViewRange{.OffsetInBytes = offsetInBytes, .SizeInBytes = sizeInBytes, .StrideInBytes = strideInBytes}};
}

RhiResourceViewDesc RhiResourceViewDesc::BufferUnorderedAccess(RhiResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes, std::uint64_t offsetInBytes) noexcept
{
	return RhiResourceViewDesc{
		.Kind = RhiResourceViewKind::BufferUnorderedAccess,
		.Resource = resource,
		.Buffer = RhiBufferViewRange{.OffsetInBytes = offsetInBytes, .SizeInBytes = sizeInBytes, .StrideInBytes = strideInBytes}};
}
