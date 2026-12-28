// The key that lets the day pass in the game.

#include "Game/TimeOfDayInput.h"

#include "Platform/Public/Input/InputSystem.h"

#include <variant>

TimeOfDayInput::TimeOfDayInput(InputSystem& input)
{
	m_inputHandle = input.OnInput().Subscribe(
		[this](const InputEvent& event)
		{
			const auto* key = std::get_if<KeyboardEvent>(&event);
			const bool bTogglePressed = key != nullptr && key->KeyCode == Key::T;
			if (bTogglePressed)
			{
				m_bDayPassing = key->bPressed;
			}
		});
}
