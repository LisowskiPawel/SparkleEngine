#include "PCH.h"
#include "Input/InputSystemState.h"
#include "Input/SdlKeyboardInput.h"
#include "Window/SdlWindowInterop.h"
#include <SDL3/SDL.h>
#include "Window/Window.h"

template <typename TEvent> void InputSystem::State::ProcessEvent(const TEvent& event)
{
	const InputLayer targetLayer = MouseCaptureLayer ? *MouseCaptureLayer : FocusRouter.ResolveTargetLayer(event);

	UpdateStateFromEvent(GlobalState, event);
	InputState& targetState = GetRoutedState(targetLayer);
	UpdateStateFromEvent(targetState, event);

	// Queue before user code so nested cancellation removes this event as well.
	Dispatcher.QueueDeferred(event, targetLayer);
	Dispatcher.DispatchImmediate(event, targetLayer);
}

void InputSystem::State::HandleWindowEvent(const SdlWindowEvent& message)
{
	if (BoundWindow->ShouldClose() || message.IsCanceled())
	{
		return;
	}
	const SDL_Event& event = message.Value;
	switch (event.type)
	{
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
			GlobalState.SetModifiers(TranslateSdlModifiers(SDL_GetModState()));
			break;
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
		{
			const KeyboardEvent key{.KeyCode = TranslateSdlKey(event.key.key), .Modifiers = TranslateSdlModifiers(event.key.mod), .bPressed = event.key.down, .bRepeat = event.key.repeat};
			// An interrupted press may already have delivered its logical release.
			if (key.bPressed || GlobalState.IsKeyDown(key.KeyCode))
			{
				ProcessEvent(key);
			}
			break;
		}
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			RouteMouseButton(event.button);
			break;
		case SDL_EVENT_MOUSE_MOTION:
			ProcessEvent(MouseMoveEvent{.Position = {event.motion.x, event.motion.y}, .Delta = {event.motion.xrel, event.motion.yrel}, .Modifiers = GlobalState.GetModifiers()});
			break;
		case SDL_EVENT_MOUSE_WHEEL:
		{
			const float direction = event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
			const MousePosition position{event.wheel.mouse_x, event.wheel.mouse_y};
			if (event.wheel.y != 0.0f)
			{
				ProcessEvent(MouseWheelEvent{event.wheel.y * direction, position, false});
			}
			if (event.wheel.x != 0.0f && !message.IsCanceled())
			{
				ProcessEvent(MouseWheelEvent{event.wheel.x * direction, position, true});
			}
			break;
		}
		default:
			break;
	}
}

void InputSystem::State::RouteMouseButton(const SDL_MouseButtonEvent& event)
{
	MouseButton button;
	switch (event.button)
	{
		case SDL_BUTTON_LEFT:
			button = MouseButton::Left;
			break;
		case SDL_BUTTON_MIDDLE:
			button = MouseButton::Middle;
			break;
		case SDL_BUTTON_RIGHT:
			button = MouseButton::Right;
			break;
		default:
			return;
	}

	// SDL's pump may already have acquired later keys; retain the preceding key event's modifiers.
	const MouseButtonEvent mouse{.Button = button, .Position = {event.x, event.y}, .Modifiers = GlobalState.GetModifiers(), .bPressed = event.down};
	if (mouse.bPressed)
	{
		PointerAction action(ActivePointerAction);
		const InputLayer targetLayer = MouseCaptureLayer ? *MouseCaptureLayer : FocusRouter.ResolveTargetLayer(mouse);
		SetActiveLayer(targetLayer);
		if (action.bCanceled)
		{
			return;
		}
	}
	else if (!GlobalState.IsMouseButtonDown(mouse.Button))
	{
		return;
	}

	// Resolve again after focus callbacks, which can change routing.
	ProcessEvent(mouse);
}

void InputSystem::State::UpdateStateFromEvent(InputState& state, const KeyboardEvent& event)
{
	if (!event.bRepeat || !state.IsKeyDown(event.KeyCode))
	{
		state.SetKeyState(event.KeyCode, event.bPressed ? ButtonState::Pressed : ButtonState::Released);
	}
	state.SetModifiers(event.Modifiers);
}

void InputSystem::State::UpdateStateFromEvent(InputState& state, const MouseButtonEvent& event)
{
	state.SetMouseButtonState(event.Button, event.bPressed ? ButtonState::Pressed : ButtonState::Released);
	state.SetMousePosition(event.Position.X, event.Position.Y);
	state.SetModifiers(event.Modifiers);
}

void InputSystem::State::UpdateStateFromEvent(InputState& state, const MouseMoveEvent& event)
{
	state.SetMousePosition(event.Position.X, event.Position.Y);
	state.SetModifiers(event.Modifiers);
}

void InputSystem::State::UpdateStateFromEvent(InputState& state, const MouseWheelEvent& event)
{
	state.SetMousePosition(event.Position.X, event.Position.Y);
}
