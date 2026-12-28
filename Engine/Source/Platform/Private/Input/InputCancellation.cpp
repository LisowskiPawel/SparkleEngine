// Releases held keys and buttons when input is canceled or the game loses focus.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/Window.h"

void InputSystemState::Cancel(InputCancellation scope)
{
	++PointerEpoch;
	const InputState released = GameHeld;
	const bool bIsAll = scope == InputCancellation::All;
	if (bIsAll)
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
	const bool bIsAll = scope == InputCancellation::All;
	if (bIsAll)
	{
		for (std::size_t index = 0; index < released.m_keys.size(); ++index)
		{
			const bool bHasKeys = static_cast<bool>(released.m_keys[index]);
			if (bHasKeys)
			{
				GameInput.Broadcast(KeyboardEvent{static_cast<Key>(index)});
			}
		}
	}

	for (std::size_t index = 0; index < released.m_buttons.size(); ++index)
	{
		const bool bHasButtons = static_cast<bool>(released.m_buttons[index]);
		if (bHasButtons)
		{
			GameInput.Broadcast(MouseButtonEvent{static_cast<MouseButton>(index)});
		}
	}
}
