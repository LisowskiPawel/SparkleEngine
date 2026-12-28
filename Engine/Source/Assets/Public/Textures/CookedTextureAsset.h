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
	std::uint32_t magic = kCookedTextureAssetMagic;
	std::uint32_t width = 0;
	std::uint32_t height = 0;
	std::uint32_t format = 0;
	std::uint32_t formatIntent = static_cast<std::uint32_t>(TextureFormatIntent::Unknown);
	std::uint32_t mipCount = 0;
	std::uint32_t packedLayout = PackCookedTextureLayout(RhiTextureDimension::Texture2D, 1);

	constexpr bool HasExpectedMagic() const noexcept { return magic == kCookedTextureAssetMagic; }

	constexpr std::uint16_t GetArraySize() const noexcept { return static_cast<std::uint16_t>(packedLayout & 0xffffu); }

	constexpr RhiTextureDimension GetDimension() const noexcept { return static_cast<RhiTextureDimension>((packedLayout >> 16u) & 0xffu); }
};

struct CookedTextureMipHeader
{
	std::uint32_t width = 1;
	std::uint32_t height = 1;
	std::uint32_t rowPitch = 0;
	std::uint32_t slicePitch = 0;
	std::uint32_t dataSize = 0;
	std::uint32_t reserved = 0;
};

// Both headers are stored as whole records, so their layout is part of the file format.
static_assert(sizeof(CookedTextureAssetHeader) == 28);
static_assert(sizeof(CookedTextureMipHeader) == 24);
