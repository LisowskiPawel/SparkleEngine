// The on-disk layout of a cooked texture file: one asset header, then one mip header per subresource, then the pixels.

#pragma once

#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <cstdint>

// Whether the cooked pixels hold sRGB-encoded color or linear data.
enum class TextureFormatIntent : std::uint8_t
{
	Unknown,
	ColorSrgb,
	DataLinear
};

inline constexpr std::uint32_t kCookedTextureAssetMagic = 0x58455453u; // STEX
inline constexpr std::uint32_t kMaximumCookedTextureDimension = 16384;
inline constexpr std::uint32_t kMaximumCookedTextureArraySize = 2048;

constexpr std::uint32_t PackCookedTextureLayout(RhiTextureDimension dimension, std::uint16_t arraySize) noexcept
{
	return static_cast<std::uint32_t>(arraySize) | (static_cast<std::uint32_t>(dimension) << 16u);
}

struct CookedTextureAssetHeader
{
	std::uint32_t Magic = kCookedTextureAssetMagic;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t Format = 0;
	std::uint32_t FormatIntent = static_cast<std::uint32_t>(TextureFormatIntent::Unknown);
	std::uint32_t MipCount = 0;
	std::uint32_t PackedLayout = PackCookedTextureLayout(RhiTextureDimension::Texture2D, 1);

	constexpr bool HasExpectedMagic() const noexcept { return Magic == kCookedTextureAssetMagic; }

	constexpr std::uint16_t GetArraySize() const noexcept { return static_cast<std::uint16_t>(PackedLayout & 0xffffu); }

	constexpr RhiTextureDimension GetDimension() const noexcept { return static_cast<RhiTextureDimension>((PackedLayout >> 16u) & 0xffu); }
};

struct CookedTextureMipHeader
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint32_t RowPitch = 0;
	std::uint32_t SlicePitch = 0;
	std::uint32_t DataSize = 0;
	std::uint32_t Reserved = 0;
};

// Both headers are stored as whole records, so their layout is part of the file format.
static_assert(sizeof(CookedTextureAssetHeader) == 28);
static_assert(sizeof(CookedTextureMipHeader) == 24);
