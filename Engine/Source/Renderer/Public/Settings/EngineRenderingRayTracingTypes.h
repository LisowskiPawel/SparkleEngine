// The ray-tracing choices a user can select, named for the settings that store them and the tools that show them.

#pragma once

#include <cstdint>

enum class GBufferAlgorithm : std::uint8_t
{
	Rasterized,
	RayTracing
};
