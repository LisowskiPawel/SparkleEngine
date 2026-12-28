// The private state of the input system and the operations that route, deliver and cancel input.

#pragma once

#include "Platform/Public/Input/InputSystem.h"
#include "Platform/Public/Input/InputState.h"
#include "Core/Public/Events/ScopedEventHandle.h"
#include <SDL3/SDL_rect.h>

enum class InputCancellation : std::uint8_t;
struct SdlWindowEvent;
struct SDL_KeyboardEvent;
struct SDL_MouseButtonEvent;
struct SDL_MouseMotionEvent;

// Who receives input: the editor's interface, which reads the window's events itself, or the game's subscribers.
enum class InputFocus : std::uint8_t
{
	Editor,
	Game
};

struct InputSystemState final
{
	void HandleWindowEvent(const SdlWindowEvent& message);
	void RouteKeyboardEvent(const SDL_KeyboardEvent& event);
	void RouteMouseButtonEvent(const SDL_MouseButtonEvent& event);
	void RouteMouseMotionEvent(const SDL_MouseMotionEvent& event);
	void RouteMouseWheelEvent(const SdlWindowEvent& message);

	static void TrackEvent(const InputEvent& event, InputState& state) noexcept;
	void Route(const InputEvent& event, InputFocus receiver);

	InputFocus ResolvePointFocus(SDL_FPoint position) const noexcept;
	void Focus(InputFocus focus);
	void Cancel(InputCancellation scope);
	void ReleaseGameInput(const InputState& released, InputCancellation scope);
	bool ReleaseRelativeMode();

	Event<void(const InputEvent&)> GameInput;

	// Everything the window reports held, whoever receives it.
	InputState Held;
	// What the game was told is held; empty while the editor has focus.
	InputState GameHeld;

	std::uint64_t PointerEpoch = 0;
	InputFocus Focused = InputFocus::Game;
	SDL_FRect Viewport{};
	bool bEditorRouting = false;
	bool bInteractionDisabled = false;
	bool bCaptured = false;

	Window* BoundWindow = nullptr;
	ScopedEventHandle WindowEventHandle;
	ScopedEventHandle WindowCancellationHandle;
};
