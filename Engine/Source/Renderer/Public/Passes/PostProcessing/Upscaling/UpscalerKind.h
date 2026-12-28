// How the scene reaches the output resolution.

#pragma once

#include <cstdint>

enum class UpscalerKind : std::uint8_t
{
	Linear = 0,
	NvidiaDlss = 1
};
