#pragma once

#include <cstdint>

// Instance contributions select these records in the material pipeline's shader table.
enum class RayTracingMaterialHitGroup : std::uint8_t
{
	Opaque,
	AlphaTested,
};
