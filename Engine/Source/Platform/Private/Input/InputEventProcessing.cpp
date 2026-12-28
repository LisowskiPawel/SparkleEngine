// Turns native window events into the engine's input events.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/SdlWindowInterop.h"
#include "Platform/Public/Window/Window.h"
#include <SDL3/SDL_events.h>

void InputSystemState::TrackEvent(const InputEvent& event, InputState& state) noexcept
{
	{
		const auto* key = std::get_if<KeyboardEvent>(&event);
		const bool bHasKey = static_cast<bool>(key);
		if (bHasKey)
		{
			state.m_keys[static_cast<std::size_t>(key->KeyCode)] = key->bPressed;
		}
		else
		{
			const auto* button = std::get_if<MouseButtonEvent>(&event);
			const bool bHasButton = static_cast<bool>(button);
			if (bHasButton)
			{
				state.m_buttons[static_cast<std::size_t>(button->Button)] = button->bPressed;
			}
		}
	}
}

void InputSystemState::Route(const InputEvent& event, InputFocus receiver)
{
	TrackEvent(event, Held);

	const InputFocus target = bCaptured ? Focused : receiver;
	const bool bIsGame = target == InputFocus::Game;
	if (bIsGame)
	{
		TrackEvent(event, GameHeld);
		GameInput.Broadcast(event);
	}
}

void InputSystemState::RouteKeyboardEvent(const SDL_KeyboardEvent& event)
{
	const auto code = static_cast<unsigned>(event.scancode);
	const Key keyCode = code < static_cast<unsigned>(Key::Count) ? static_cast<Key>(code) : Key::Unknown;
	const bool bWasPressed = Held.IsKeyDown(keyCode);
	const bool bUpdateKey = event.down || bWasPressed;
	if (bUpdateKey)
	{
		Route(KeyboardEvent{keyCode, event.down}, Focused);
	}
}

void InputSystemState::RouteMouseButtonEvent(const SDL_MouseButtonEvent& event)
{
	static constexpr MouseButton buttons[] = {MouseButton::Left, MouseButton::Middle, MouseButton::Right};
	const bool bSupportedButton = event.button >= SDL_BUTTON_LEFT && event.button <= SDL_BUTTON_RIGHT;
	if (!bSupportedButton)
	{
		return;
	}

	const MouseButton button = buttons[event.button - SDL_BUTTON_LEFT];
	const SDL_FPoint position{event.x, event.y};
	const bool bPressed = static_cast<bool>(event.down);
	if (bPressed)
	{
		const std::uint64_t epoch = PointerEpoch;
		const InputFocus pressedFocus = bCaptured ? Focused : ResolvePointFocus(position);
		Focus(pressedFocus);
		const bool bEpochDiffers = epoch != PointerEpoch;
		if (bEpochDiffers)
		{
			return;
		}
	}
	else
	{
		const bool bButtons = static_cast<bool>(Held.m_buttons[static_cast<std::size_t>(button)]);
		if (!bButtons)
		{
			return;
		}
	}

	Route(MouseButtonEvent{button, event.down}, Focused);
}

void InputSystemState::RouteMouseMotionEvent(const SDL_MouseMotionEvent& event)
{
	const InputFocus receiver = Focused == InputFocus::Editor ? InputFocus::Editor : ResolvePointFocus({event.x, event.y});
	Route(MouseMoveEvent{{event.xrel, event.yrel}}, receiver);
}

void InputSystemState::RouteMouseWheelEvent(const SdlWindowEvent& message)
{
	const SDL_MouseWheelEvent& event = message.Value.wheel;
	const SDL_FPoint position{event.mouse_x, event.mouse_y};
	const float direction = event.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;

	const bool bHasY = event.y != 0.0f;
	if (bHasY)
	{
		const InputFocus receiver = ResolvePointFocus(position);
		Route(MouseWheelEvent{event.y * direction, false}, receiver);
	}

	const bool bRouteHorizontal = event.x != 0.0f && !message.IsCanceled();
	if (bRouteHorizontal)
	{
		const InputFocus receiver = ResolvePointFocus(position);
		Route(MouseWheelEvent{event.x * direction, true}, receiver);
	}
}

void InputSystemState::HandleWindowEvent(const SdlWindowEvent& message)
{
	const bool bWindowClosing = BoundWindow->ShouldClose();
	const bool bCancelRequested = bWindowClosing || message.IsCanceled();
	if (bCancelRequested)
	{
		return;
	}

	const SDL_Event& event = message.Value;
	switch (event.type)
	{
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			RouteKeyboardEvent(event.key);
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			RouteMouseButtonEvent(event.button);
			break;
		case SDL_EVENT_MOUSE_MOTION:
			RouteMouseMotionEvent(event.motion);
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			RouteMouseWheelEvent(message);
			break;
		default:
			break;
	}
}
