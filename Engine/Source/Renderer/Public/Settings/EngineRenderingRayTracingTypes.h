#pragma once

#include <cstdint>

enum class GBufferAlgorithm : std::uint8_t
{
	Rasterized,
	RayTracing
};
