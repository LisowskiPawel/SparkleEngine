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
			if (key != nullptr && key->KeyCode == Key::T)
			{
				m_bDayPassing = key->bPressed;
			}
		});
}
