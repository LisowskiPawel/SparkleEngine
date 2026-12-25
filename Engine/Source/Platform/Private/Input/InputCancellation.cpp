// Releases held keys and buttons when input is canceled or a layer loses focus.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/Window.h"

void InputSystemState::Cancel(InputCancellation scope)
{
	++PointerEpoch;
	const auto canceled = Layers;
	if (scope == InputCancellation::All)
	{
		Layers = {};
		FocusedLayer = bEditorRouting ? InputLayer::UI : InputLayer::Gameplay;
		for (auto& epoch : LayerEpochs)
		{
			++epoch;
		}
		Deferred.clear();
	}
	else
	{
		for (auto& state : Layers)
		{
			state.m_buttons.reset();
		}
		std::erase_if(Deferred, [](const auto& routed) { return !std::holds_alternative<KeyboardEvent>(routed.Event); });
	}
	ReleaseRelativeMode();
	for (const auto layer : {InputLayer::UI, InputLayer::Gameplay, InputLayer::System})
	{
		Release(canceled[static_cast<std::size_t>(layer)], layer, scope);
	}
}

void InputSystemState::Release(const InputState& state, InputLayer layer, InputCancellation scope)
{
	if (scope == InputCancellation::All)
	{
		for (std::size_t index = 0; index < state.m_keys.size(); ++index)
		{
			if (state.m_keys[index])
			{
				Dispatch(KeyboardEvent{static_cast<Key>(index)}, layer, std::nullopt);
			}
		}
	}
	for (std::size_t index = 0; index < state.m_buttons.size(); ++index)
	{
		if (state.m_buttons[index])
		{
			Dispatch(MouseButtonEvent{static_cast<MouseButton>(index), state.m_position}, layer, std::nullopt);
		}
	}
}
