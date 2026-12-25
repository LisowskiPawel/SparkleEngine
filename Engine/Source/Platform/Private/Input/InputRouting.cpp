// Decides which input layer receives pointer and keyboard events.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/Window.h"
#include <utility>

void InputSystem::BeginInputRoutingFrame(bool bInteractionDisabled, bool bTextInputActive)
{
	m_state->Viewport = {};
	m_state->bInteractionDisabled = bInteractionDisabled;
	const bool bFirstFrame = !std::exchange(m_state->bEditorRouting, true);
	const bool bUiOwnsInteraction = bInteractionDisabled || bTextInputActive;
	if (bFirstFrame || bUiOwnsInteraction)
	{
		m_state->Focus(InputLayer::UI);
	}
}

void InputSystem::SetViewportInputRegion(float left, float top, float right, float bottom)
{
	m_state->Viewport = {left, top, right - left, bottom - top};
}

InputLayer InputSystemState::ResolvePointLayer(MousePosition position) const noexcept
{
	if (!bEditorRouting)
	{
		return FocusedLayer;
	}
	const bool bWithinX = position.X >= Viewport.x && position.X < Viewport.x + Viewport.w;
	const bool bWithinY = position.Y >= Viewport.y && position.Y < Viewport.y + Viewport.h;
	const bool bInViewport = bWithinX && bWithinY;
	return bInViewport && !bInteractionDisabled ? InputLayer::Gameplay : InputLayer::UI;
}

void InputSystemState::Focus(InputLayer layer)
{
	const auto previous = std::exchange(FocusedLayer, layer);
	if (previous == layer)
	{
		return;
	}
	const auto index = static_cast<std::size_t>(previous);
	const InputState canceled = std::exchange(Layers[index], InputState{});
	++LayerEpochs[index];
	ReleaseRelativeMode();
	Release(canceled, previous, InputCancellation::All);
}
