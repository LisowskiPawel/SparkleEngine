// The render resolution presets shared by spatial and temporal upscalers.

#pragma once

#include <cstdint>

enum class UpscalerQualityMode : std::uint8_t
{
	Native = 0,
	Quality = 1,
	Balanced = 2,
	Performance = 3,
	UltraPerformance = 4
};
