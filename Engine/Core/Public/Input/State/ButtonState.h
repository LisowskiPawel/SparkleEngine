#pragma once

#include <cstdint>

enum class ButtonState : std::uint8_t
{
	Up = 0,
	Pressed = 1,
	Held = 2,
	Released = 3,
};
