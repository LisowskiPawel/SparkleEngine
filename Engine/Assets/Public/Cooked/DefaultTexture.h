#pragma once

#include <array>
#include <cstdint>

enum class DefaultTexture : std::uint8_t
{
	Checkerboard,
	White,
	Black,
	Red,
	Green,
	Blue,
	Normal,
	Sky,

	Count
};

inline constexpr std::array DefaultTexturePaths{
	"Defaults/default_checkerboard.stex",
	"Defaults/default_white.stex",
	"Defaults/default_black.stex",
	"Defaults/default_red.stex",
	"Defaults/default_green.stex",
	"Defaults/default_blue.stex",
	"Defaults/default_normal.stex",
	"Defaults/default_cubemap.stex",
};

static_assert(DefaultTexturePaths.size() == static_cast<std::uint8_t>(DefaultTexture::Count));
