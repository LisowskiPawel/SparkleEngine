// How HDR scene colour is mapped to the display.

#pragma once

#include <cstdint>

enum class EngineToneMapper : std::uint8_t
{
	Reinhard,
	AcesApprox,
	AcesFilmic,
};
