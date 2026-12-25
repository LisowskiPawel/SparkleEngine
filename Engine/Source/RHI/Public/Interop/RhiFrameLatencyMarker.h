#pragma once

#include <cstdint>

enum class RhiFrameLatencyMarker : std::uint8_t
{
	SimulationStart = 0,
	SimulationEnd,
	RenderSubmitStart,
	RenderSubmitEnd,
	PresentStart,
	PresentEnd,
};
