#pragma once

#include <cstdint>

enum class RayTracingTraceMode : std::uint8_t
{
	None,
	Inline,
	Pipeline,
};
