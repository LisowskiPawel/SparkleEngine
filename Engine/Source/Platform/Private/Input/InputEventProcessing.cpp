// Turns native window events into the engine's input events.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/SdlWindowInterop.h"
#include "Platform/Public/Window/Window.h"
#include <SDL3/SDL_events.h>

void InputSystemState::TrackEvent(const InputEvent& event, InputState& state) noexcept
{
	if (const auto* key = std::get_if<KeyboardEvent>(&event))
	{
		state.m_keys[static_cast<std::size_t>(key->KeyCode)] = key->bPressed;
	}
	else if (const auto* button = std::get_if<MouseButtonEvent>(&event))
	{
		state.m_buttons[static_cast<std::size_t>(button->Button)] = button->bPressed;
	}
}

void InputSystemState::Route(const InputEvent& event, InputFocus receiver)
{
	TrackEvent(event, Held);
	const InputFocus target = bCaptured ? Focused : receiver;
	if (target == InputFocus::Game)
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
	if (event.down || bWasPressed)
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
	if (event.down)
	{
		const std::uint64_t epoch = PointerEpoch;
		const InputFocus pressedFocus = bCaptured ? Focused : ResolvePointFocus(position);
		Focus(pressedFocus);
		if (epoch != PointerEpoch)
		{
			return;
		}
	}
	else if (!Held.m_buttons[static_cast<std::size_t>(button)])
	{
		return;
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
	if (event.y != 0.0f)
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
	if (bWindowClosing || message.IsCanceled())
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
