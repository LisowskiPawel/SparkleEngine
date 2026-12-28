// The key that lets the day pass in the game.

#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"

class InputSystem;

class TimeOfDayInput final
{
public:
	explicit TimeOfDayInput(InputSystem& input);
	TimeOfDayInput(const TimeOfDayInput&) = delete;
	TimeOfDayInput& operator=(const TimeOfDayInput&) = delete;

	// The day passes while T is held.
	bool IsDayPassing() const noexcept { return m_bDayPassing; }

private:
	ScopedEventHandle m_inputHandle;
	bool m_bDayPassing = false;
};
