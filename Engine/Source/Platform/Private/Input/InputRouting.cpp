// Decides whether the game or the editor's interface receives pointer and keyboard events.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/Window.h"
#include <utility>

void InputSystem::BeginInputRoutingFrame(bool bInteractionDisabled, bool bTextInputActive)
{
	m_state->Viewport = {};
	m_state->bInteractionDisabled = bInteractionDisabled;

	const bool bFirstFrame = !std::exchange(m_state->bEditorRouting, true);
	const bool bEditorOwnsInteraction = bInteractionDisabled || bTextInputActive;
	const bool bResetInteraction = bFirstFrame || bEditorOwnsInteraction;
	if (bResetInteraction)
	{
		m_state->Focus(InputFocus::Editor);
	}
}

void InputSystem::SetViewportInputRegion(float left, float top, float right, float bottom)
{
	m_state->Viewport = {left, top, right - left, bottom - top};
}

InputFocus InputSystemState::ResolvePointFocus(SDL_FPoint position) const noexcept
{
	if (!bEditorRouting)
	{
		return Focused;
	}

	const bool bWithinX = position.x >= Viewport.x && position.x < Viewport.x + Viewport.w;
	const bool bWithinY = position.y >= Viewport.y && position.y < Viewport.y + Viewport.h;
	const bool bInViewport = bWithinX && bWithinY;
	const auto pointFocus = bInViewport && !bInteractionDisabled ? InputFocus::Game : InputFocus::Editor;
	return pointFocus;
}

void InputSystemState::Focus(InputFocus focus)
{
	const InputFocus previous = std::exchange(Focused, focus);
	const bool bPreviousMatches = previous == focus;
	if (bPreviousMatches)
	{
		return;
	}

	const InputState released = std::exchange(GameHeld, InputState{});
	ReleaseRelativeMode();
	ReleaseGameInput(released, InputCancellation::All);
}
