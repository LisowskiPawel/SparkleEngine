// Releases held keys and buttons when input is canceled or the game loses focus.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/Window.h"

void InputSystemState::Cancel(InputCancellation scope)
{
	++PointerEpoch;
	const InputState released = GameHeld;
	if (scope == InputCancellation::All)
	{
		Held = {};
		GameHeld = {};
		Focused = bEditorRouting ? InputFocus::Editor : InputFocus::Game;
	}
	else
	{
		Held.m_buttons.reset();
		GameHeld.m_buttons.reset();
	}

	ReleaseRelativeMode();
	ReleaseGameInput(released, scope);
}

void InputSystemState::ReleaseGameInput(const InputState& released, InputCancellation scope)
{
	if (scope == InputCancellation::All)
	{
		for (std::size_t index = 0; index < released.m_keys.size(); ++index)
		{
			if (released.m_keys[index])
			{
				GameInput.Broadcast(KeyboardEvent{static_cast<Key>(index)});
			}
		}
	}

	for (std::size_t index = 0; index < released.m_buttons.size(); ++index)
	{
		if (released.m_buttons[index])
		{
			GameInput.Broadcast(MouseButtonEvent{static_cast<MouseButton>(index)});
		}
	}
}
