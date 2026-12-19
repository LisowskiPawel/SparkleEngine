#include "Input/InputSystemState.h"
#include "Window/SdlWindowInterop.h"
#include "Window/Window.h"
#include <SDL3/SDL_events.h>
#include <algorithm>
#include <type_traits>

void InputSystem::State::TrackEvent(InputState& state, const InputEvent& event) noexcept
{
	std::visit(
	    [&state](const auto& value)
	    {
		    using EventType = std::decay_t<decltype(value)>;
		    if constexpr (std::is_same_v<EventType, KeyboardEvent>)
		    {
			    state.m_keys[static_cast<std::size_t>(value.KeyCode)] = value.bPressed;
		    }
		    else
		    {
			    state.m_position = value.Position;
		    }
		    if constexpr (std::is_same_v<EventType, MouseButtonEvent>)
		    {
			    state.m_buttons[static_cast<std::size_t>(value.Button)] = value.bPressed;
		    }
	    },
	    event);
}

void InputSystem::State::Publish(const InputEvent& event, InputLayer layer)
{
	const auto target = bCaptured ? FocusedLayer : layer;
	const auto index = static_cast<std::size_t>(target);
	TrackEvent(Layers.front(), event);
	TrackEvent(Layers[index], event);

	const bool bHasDeferred = std::ranges::any_of(Subscriptions, [target](const auto& entry) { return entry->Matches(target, DispatchMode::Deferred); });
	if (bHasDeferred)
	{
		Deferred.push_back({event, target, LayerEpochs[index]});
	}
	Dispatch(event, target, DispatchMode::Immediate);
}

InputLayer InputSystem::State::ResolveKeyboardLayer() const noexcept
{
	return bInteractionDisabled ? InputLayer::UI : FocusedLayer;
}

void InputSystem::State::RouteKeyboardEvent(const SDL_KeyboardEvent& event)
{
	const auto code = static_cast<unsigned>(event.scancode);
	const auto keyCode = code < static_cast<unsigned>(Key::Count) ? static_cast<Key>(code) : Key::Unknown;
	const KeyboardEvent key{keyCode, event.down, event.repeat};
	const bool bWasPressed = Layers.front().IsKeyDown(keyCode);
	if (key.bPressed || bWasPressed)
	{
		Publish(key, ResolveKeyboardLayer());
	}
}

void InputSystem::State::RouteMouseButtonEvent(const SDL_MouseButtonEvent& event)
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

	const auto layer = event.down ? ResolvePointLayer(position) : ResolveKeyboardLayer();
	Publish(MouseButtonEvent{button, position, event.down}, layer);
}

void InputSystem::State::RouteMouseMotionEvent(const SDL_MouseMotionEvent& event)
{
	const MousePosition position{event.x, event.y};
	const bool bUiFocused = bEditorRouting && FocusedLayer != InputLayer::Gameplay;
	const auto layer = bUiFocused ? InputLayer::UI : ResolvePointLayer(position);
	Publish(MouseMoveEvent{position, {event.xrel, event.yrel}}, layer);
}

void InputSystem::State::RouteMouseWheelEvent(const SdlWindowEvent& message)
{
	const auto& event = message.Value.wheel;
	const MousePosition position{event.mouse_x, event.mouse_y};
	const float direction = event.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
	if (event.y != 0.0f)
	{
		Publish(MouseWheelEvent{event.y * direction, position, false}, ResolvePointLayer(position));
	}
	const bool bRouteHorizontal = event.x != 0.0f && !message.IsCanceled();
	if (bRouteHorizontal)
	{
		Publish(MouseWheelEvent{event.x * direction, position, true}, ResolvePointLayer(position));
	}
}

void InputSystem::State::HandleWindowEvent(const SdlWindowEvent& message)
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
