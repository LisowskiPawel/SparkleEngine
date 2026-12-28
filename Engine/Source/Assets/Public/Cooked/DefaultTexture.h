// Names the textures the engine substitutes when a material or sky supplies none.

#pragma once

#include <array>
#include <cstdint>

enum class DefaultTexture : std::uint8_t
{
	White,
	Black,
	Normal,
	Sky,

	Count
};

inline constexpr std::array DefaultTexturePaths{
	"Defaults/default_white.stex",
	"Defaults/default_black.stex",
	"Defaults/default_normal.stex",
	"Defaults/default_cubemap.stex",
};

static_assert(DefaultTexturePaths.size() == static_cast<std::uint8_t>(DefaultTexture::Count));
