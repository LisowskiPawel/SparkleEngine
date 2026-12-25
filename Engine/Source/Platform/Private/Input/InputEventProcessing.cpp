// Turns native window events into the engine's input events.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/SdlWindowInterop.h"
#include "Platform/Public/Window/Window.h"
#include <SDL3/SDL_events.h>
#include <algorithm>

void InputSystemState::TrackEvent(const InputEvent& event, InputState& state) noexcept
{
	if (const auto* key = std::get_if<KeyboardEvent>(&event))
	{
		state.m_keys[static_cast<std::size_t>(key->KeyCode)] = key->bPressed;
	}
	else if (const auto* button = std::get_if<MouseButtonEvent>(&event))
	{
		state.m_buttons[static_cast<std::size_t>(button->Button)] = button->bPressed;
		state.m_position = button->Position;
	}
	else if (const auto* move = std::get_if<MouseMoveEvent>(&event))
	{
		state.m_position = move->Position;
	}
	else
	{
		state.m_position = std::get<MouseWheelEvent>(event).Position;
	}
}

void InputSystemState::Publish(const InputEvent& event, InputLayer layer)
{
	const auto target = bCaptured ? FocusedLayer : layer;
	const auto index = static_cast<std::size_t>(target);
	TrackEvent(event, Layers.front());
	TrackEvent(event, Layers[index]);

	const bool bHasDeferred = std::ranges::any_of(Subscriptions, [target](const auto& entry) { return entry->Matches(target, DispatchMode::Deferred); });
	if (bHasDeferred)
	{
		Deferred.push_back({event, target, LayerEpochs[index]});
	}
	Dispatch(event, target, DispatchMode::Immediate);
}

void InputSystemState::RouteKeyboardEvent(const SDL_KeyboardEvent& event)
{
	const auto code = static_cast<unsigned>(event.scancode);
	const auto keyCode = code < static_cast<unsigned>(Key::Count) ? static_cast<Key>(code) : Key::Unknown;
	const KeyboardEvent key{keyCode, event.down, event.repeat};
	const bool bWasPressed = Layers.front().IsKeyDown(keyCode);
	if (key.bPressed || bWasPressed)
	{
		Publish(key, FocusedLayer);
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
	const MousePosition position{event.x, event.y};
	if (event.down)
	{
		const auto epoch = PointerEpoch;
		Focus(bCaptured ? FocusedLayer : ResolvePointLayer(position));
		if (epoch != PointerEpoch)
		{
			return;
		}
	}
	else if (!Layers.front().IsMouseButtonDown(button))
	{
		return;
	}

	Publish(MouseButtonEvent{button, position, event.down}, FocusedLayer);
}

void InputSystemState::RouteMouseMotionEvent(const SDL_MouseMotionEvent& event)
{
	const MousePosition position{event.x, event.y};
	const auto layer = FocusedLayer == InputLayer::UI ? InputLayer::UI : ResolvePointLayer(position);
	Publish(MouseMoveEvent{position, {event.xrel, event.yrel}}, layer);
}

void InputSystemState::RouteMouseWheelEvent(const SdlWindowEvent& message)
{
	const auto& event = message.Value.wheel;
	const MousePosition position{event.mouse_x, event.mouse_y};
	const float direction = event.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
	if (event.y != 0.0f)
	{
		const auto layer = ResolvePointLayer(position);
		Publish(MouseWheelEvent{event.y * direction, position, false}, layer);
	}
	const bool bRouteHorizontal = event.x != 0.0f && !message.IsCanceled();
	if (bRouteHorizontal)
	{
		const auto layer = ResolvePointLayer(position);
		Publish(MouseWheelEvent{event.x * direction, position, true}, layer);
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
