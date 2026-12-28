// Describes how a shader or an attachment sees a part of a resource.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>

struct RhiResourceViewHandle
{
	std::uint32_t Value = 0;

	constexpr explicit operator bool() const noexcept
	{
		const bool bValid = Value != 0;
		return bValid;
	}

	constexpr bool operator==(const RhiResourceViewHandle&) const noexcept = default;
};

enum class RhiResourceViewKind : std::uint8_t
{
	TextureShaderResource = 0,
	TextureUnorderedAccess = 1,
	RenderTarget = 2,
	DepthStencil = 3,
	BufferShaderResource = 4,
	BufferUnorderedAccess = 5,
};

struct RhiTextureViewRange
{
	std::uint32_t MostDetailedMip = 0;
	std::uint32_t MipCount = 1;
	std::uint32_t FirstArraySlice = 0;
	std::uint32_t ArraySize = 1;
};

struct RhiBufferViewRange
{
	std::uint64_t OffsetInBytes = 0;
	std::uint64_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;
};

struct RhiResourceViewDesc
{
	RhiResourceViewKind Kind = RhiResourceViewKind::TextureShaderResource;
	RhiResourceHandle Resource = {};
	PixelFormat Format = PixelFormat::Unknown;
	RhiTextureViewRange Texture = {};
	RhiTextureDimension TextureDimension = RhiTextureDimension::Texture2D;
	RhiBufferViewRange Buffer = {};

	static SPARKLE_RHI_API RhiResourceViewDesc
	TextureShaderResource(RhiResourceHandle resource, PixelFormat format, RhiTextureViewRange range = {}, RhiTextureDimension dimension = RhiTextureDimension::Texture2D) noexcept;

	static SPARKLE_RHI_API RhiResourceViewDesc TextureUnorderedAccess(RhiResourceHandle resource, PixelFormat format) noexcept;

	static SPARKLE_RHI_API RhiResourceViewDesc RenderTarget(RhiResourceHandle resource, PixelFormat format) noexcept;

	static SPARKLE_RHI_API RhiResourceViewDesc DepthStencil(RhiResourceHandle resource, PixelFormat format) noexcept;

	static SPARKLE_RHI_API RhiResourceViewDesc BufferShaderResource(RhiResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes = 0, std::uint64_t offsetInBytes = 0) noexcept;

	static SPARKLE_RHI_API RhiResourceViewDesc BufferUnorderedAccess(RhiResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes = 0, std::uint64_t offsetInBytes = 0) noexcept;
};
