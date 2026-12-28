// How path-traced lighting is resolved.

#pragma once

#include <cstdint>

enum class LightingDenoiserKind : std::uint8_t
{
	Linear = 0,
	NvidiaDlssRayReconstruction = 1
};
