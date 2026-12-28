// Checks descriptions against the engine's rules before a backend sees them, so every API rejects the same mistakes.

#include "PCH.h"

#include "Validation/RhiValidation.h"

bool RhiValidation::IsTextureResourceDescUsable(const RhiCapabilities& capabilities, const RhiTextureResourceDesc& desc) noexcept
{
	if (desc.Width == 0 || desc.Height == 0 || desc.MipLevels == 0 || desc.ArraySize == 0 || desc.Format == PixelFormat::Unknown
		|| (desc.Dimension == RhiTextureDimension::TextureCube && desc.ArraySize != 6))
	{
		return false;
	}

	const RhiFormatSupport* const formatSupport = capabilities.FindFormatSupport(desc.Format);

	return formatSupport != nullptr && formatSupport->bSupportsTexture && (!desc.bAllowRenderTarget || formatSupport->bSupportsRenderTarget)
		&& (!desc.bAllowDepthStencil || formatSupport->bSupportsDepthStencil) && (!desc.bAllowUnorderedAccess || formatSupport->bSupportsUnorderedAccess);
}

bool RhiValidation::IsResourceViewDescUsable(const RhiResourceViewDesc& desc) noexcept
{
	switch (desc.Kind)
	{
		case RhiResourceViewKind::TextureShaderResource:
		case RhiResourceViewKind::TextureUnorderedAccess:
		case RhiResourceViewKind::RenderTarget:
		case RhiResourceViewKind::DepthStencil:
			return desc.Resource && desc.Format != PixelFormat::Unknown && desc.Texture.MipCount != 0 && desc.Texture.ArraySize != 0;
		case RhiResourceViewKind::BufferShaderResource:
		case RhiResourceViewKind::BufferUnorderedAccess:
			if (!desc.Resource || desc.Buffer.SizeInBytes == 0)
			{
				return false;
			}
			if (desc.Buffer.StrideInBytes == 0)
			{
				return desc.Buffer.OffsetInBytes % sizeof(std::uint32_t) == 0 && desc.Buffer.SizeInBytes % sizeof(std::uint32_t) == 0;
			}
			return desc.Buffer.OffsetInBytes % desc.Buffer.StrideInBytes == 0 && desc.Buffer.SizeInBytes % desc.Buffer.StrideInBytes == 0;
	}

	return false;
}

bool RhiValidation::IsRayTracingGeometryDescUsable(const RhiRayTracingGeometryDesc& geometry) noexcept
{
	return geometry.VertexBuffer.Resource && geometry.IndexBuffer.Resource && geometry.VertexStrideInBytes >= sizeof(float) * 3u && geometry.VertexCount != 0 && geometry.IndexCount != 0
		&& geometry.IndexCount % 3u == 0;
}

bool RhiValidation::IsRayTracingInstanceListUsable(std::span<const RhiRayTracingInstanceDesc> instances) noexcept
{
	return std::ranges::all_of(instances, [](const RhiRayTracingInstanceDesc& instance) { return instance.AccelerationStructure != 0 && instance.InstanceMask != 0; });
}

bool RhiValidation::IsRayTracingBufferSizeUsable(std::uint64_t sizeInBytes, std::uint64_t alignmentInBytes) noexcept
{
	return sizeInBytes != 0 && (alignmentInBytes == 0 || sizeInBytes % alignmentInBytes == 0);
}
