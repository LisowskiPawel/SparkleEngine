// Names how a material's alpha is used.

#pragma once

#include <cstdint>

enum class AlphaMode : std::uint32_t
{
	Opaque = 0,
	Mask = 1,
	Blend = 2,
};
