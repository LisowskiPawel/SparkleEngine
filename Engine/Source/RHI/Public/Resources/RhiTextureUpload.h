#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/TextureTypes.h"

#include <cstdint>
#include <span>
#include <vector>

struct RhiTextureMipUploadData
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint32_t RowPitch = 0;
	std::uint32_t SlicePitch = 0;
};

struct RhiTextureUploadDesc
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint16_t ArraySize = 1;
	std::uint16_t MipCount = 0;
	TextureResourceDimension Dimension = TextureResourceDimension::Texture2D;
	PixelFormat Format = PixelFormat::Unknown;
	// Subresources are in array-layer order, with all mips of one layer contiguous.
	std::vector<RhiTextureMipUploadData> Subresources;
	std::vector<std::uint8_t> Bytes;
	std::size_t PayloadOffset = 0;

	std::uint32_t GetSubresourceCount() const noexcept { return static_cast<std::uint32_t>(Subresources.size()); }
	std::span<const std::uint8_t> GetPayload() const noexcept { return std::span(Bytes).subspan(PayloadOffset); }
	bool IsCube() const noexcept { return Dimension == TextureResourceDimension::TextureCube; }

	SPARKLE_RHI_API bool IsValid() const noexcept;
};
