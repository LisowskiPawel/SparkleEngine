#pragma once

#include "Input/InputSystem.h"
#include "Input/InputState.h"
#include "Events/ScopedEventHandle.h"
#include <SDL3/SDL_rect.h>
#include <array>
#include <deque>
#include <optional>
#include <vector>

enum class InputCancellation : std::uint8_t;
struct SdlWindowEvent;
struct SDL_KeyboardEvent;
struct SDL_MouseButtonEvent;
struct SDL_MouseMotionEvent;

struct InputSystem::State final
{
	struct Subscription final
	{
		InputCallback Callback;
		EventHandle Handle;
		InputLayer Layer;
		DispatchMode Mode;

		bool Matches(InputLayer layer, DispatchMode mode) const noexcept;
	};

	struct RoutedEvent final
	{
		InputEvent Event;
		InputLayer Layer;
		std::uint64_t Epoch;
	};

	void HandleWindowEvent(const SdlWindowEvent& message);
	void RouteKeyboardEvent(const SDL_KeyboardEvent& event);
	void RouteMouseButtonEvent(const SDL_MouseButtonEvent& event);
	void RouteMouseMotionEvent(const SDL_MouseMotionEvent& event);
	void RouteMouseWheelEvent(const SdlWindowEvent& message);
	InputLayer ResolveKeyboardLayer() const noexcept;

	void TrackEvent(InputState& state, const InputEvent& event) noexcept;
	void Publish(const InputEvent& event, InputLayer layer);
	void Dispatch(const InputEvent& event, InputLayer layer, std::optional<DispatchMode> mode);
	InputLayer ResolvePointLayer(MousePosition position) const noexcept;
	void Focus(InputLayer layer);
	void Cancel(InputCancellation scope);
	void Release(const InputState& state, InputLayer layer, InputCancellation scope);
	bool ReleaseRelativeMode();

	std::vector<std::shared_ptr<Subscription>> Subscriptions;
	std::deque<RoutedEvent> Deferred;
	std::uint32_t NextSubscriptionId = 0;
	bool bDraining = false;
	std::array<InputState, static_cast<std::size_t>(InputLayer::Count)> Layers;
	std::array<std::uint64_t, static_cast<std::size_t>(InputLayer::Count)> LayerEpochs{};
	std::uint64_t PointerEpoch = 0;
	InputLayer FocusedLayer = InputLayer::Gameplay;
	SDL_FRect Viewport{};
	bool bEditorRouting = false;
	bool bInteractionDisabled = false;
	bool bCaptured = false;
	Window* BoundWindow = nullptr;
	ScopedEventHandle WindowEventHandle;
	ScopedEventHandle WindowCancellationHandle;
};
