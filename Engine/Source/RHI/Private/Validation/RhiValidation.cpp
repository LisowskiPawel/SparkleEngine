// Checks descriptions against the engine's rules before a backend sees them, so every API rejects the same mistakes.

#include "PCH.h"

#include "Validation/RhiValidation.h"

bool RhiValidation::IsTextureResourceDescUsable(const RhiCapabilities& capabilities, const RhiTextureResourceDesc& desc) noexcept
{
	const bool bEmptyExtent = desc.Width == 0 || desc.Height == 0;
	const bool bMissingSubresources = desc.MipLevels == 0 || desc.ArraySize == 0;
	const bool bInvalidShape = bEmptyExtent || bMissingSubresources;
	const bool bInvalidCube = desc.Dimension == RhiTextureDimension::TextureCube && desc.ArraySize != 6;
	const bool bUnsupportedTexture = desc.Format == PixelFormat::Unknown || bInvalidCube;
	const bool bInvalidTexture = bInvalidShape || bUnsupportedTexture;
	if (bInvalidTexture)
	{
		return false;
	}

	const RhiFormatSupport* const formatSupport = capabilities.FindFormatSupport(desc.Format);

	const bool bIsUnsupportedTexture = !formatSupport || !formatSupport->bSupportsTexture;
	if (bIsUnsupportedTexture)
	{
		return false;
	}

	const bool bSupportsColor = !desc.bAllowRenderTarget || formatSupport->bSupportsRenderTarget;
	const bool bSupportsDepth = !desc.bAllowDepthStencil || formatSupport->bSupportsDepthStencil;
	const bool bSupportsAttachments = bSupportsColor && bSupportsDepth;
	const bool bSupportsStorage = !desc.bAllowUnorderedAccess || formatSupport->bSupportsUnorderedAccess;
	const bool bTextureResourceDescUsable = bSupportsAttachments && bSupportsStorage;
	return bTextureResourceDescUsable;
}

bool RhiValidation::IsResourceViewDescUsable(const RhiResourceViewDesc& desc) noexcept
{
	switch (desc.Kind)
	{
		case RhiResourceViewKind::TextureShaderResource:
		case RhiResourceViewKind::TextureUnorderedAccess:
		case RhiResourceViewKind::RenderTarget:
		case RhiResourceViewKind::DepthStencil:
		{
			const bool bHasTexture = desc.Resource && desc.Format != PixelFormat::Unknown;
			const bool bHasSubresources = desc.Texture.MipCount != 0 && desc.Texture.ArraySize != 0;
			const bool bResourceViewDescUsable = bHasTexture && bHasSubresources;
			return bResourceViewDescUsable;
		}

		case RhiResourceViewKind::BufferShaderResource:
		case RhiResourceViewKind::BufferUnorderedAccess:
		{
			const bool bMissingBuffer = !desc.Resource || desc.Buffer.SizeInBytes == 0;
			if (bMissingBuffer)
			{
				return false;
			}
		}

			{
				const bool bMissingStrideInBytes = desc.Buffer.StrideInBytes == 0;
				if (bMissingStrideInBytes)
				{
					const bool bRawRangeAligned = desc.Buffer.OffsetInBytes % sizeof(std::uint32_t) == 0 && desc.Buffer.SizeInBytes % sizeof(std::uint32_t) == 0;
					return bRawRangeAligned;
				}
			}

			{
				const bool bStructuredRangeAligned = desc.Buffer.OffsetInBytes % desc.Buffer.StrideInBytes == 0 && desc.Buffer.SizeInBytes % desc.Buffer.StrideInBytes == 0;
				return bStructuredRangeAligned;
			}
	}

	return false;
}

bool RhiValidation::IsRayTracingGeometryDescUsable(const RhiRayTracingGeometryDesc& geometry) noexcept
{
	const bool bHasBuffers = geometry.VertexBuffer.Resource && geometry.IndexBuffer.Resource;
	const bool bValidVertices = geometry.VertexStrideInBytes >= sizeof(float) * 3u && geometry.VertexCount != 0;
	const bool bHasGeometry = bHasBuffers && bValidVertices;
	const bool bValidIndices = geometry.IndexCount != 0 && geometry.IndexCount % 3u == 0;
	const bool bRayTracingGeometryDescUsable = bHasGeometry && bValidIndices;
	return bRayTracingGeometryDescUsable;
}

bool RhiValidation::IsRayTracingInstanceListUsable(std::span<const RhiRayTracingInstanceDesc> instances) noexcept
{
	const bool bRayTracingInstanceListUsable = std::ranges::all_of(
		instances,
		[](const RhiRayTracingInstanceDesc& instance)
		{
			const bool bMatches = instance.AccelerationStructure != 0 && instance.InstanceMask != 0;
			return bMatches;
		});
	return bRayTracingInstanceListUsable;
}

bool RhiValidation::IsRayTracingBufferSizeUsable(std::uint64_t sizeInBytes, std::uint64_t alignmentInBytes) noexcept
{
	const bool bAligned = alignmentInBytes == 0 || sizeInBytes % alignmentInBytes == 0;
	const bool bRayTracingBufferSizeUsable = sizeInBytes != 0 && bAligned;
	return bRayTracingBufferSizeUsable;
}
