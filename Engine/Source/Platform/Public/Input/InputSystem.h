// Routes window input to layered subscribers and tracks what each layer currently holds down.

#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Core/Public/Events/EventHandle.h"
#include "Platform/Public/Input/InputEvent.h"
#include <cstdint>
#include <functional>
#include <memory>

class InputState;
class Window;
struct InputSystemState;

enum class InputLayer : std::uint8_t
{
	System,
	UI,
	Gameplay,
	Count
};

enum class DispatchMode : std::uint8_t
{
	Immediate,
	Deferred
};

using InputCallback = std::function<void(const InputEvent&)>;

// The creating thread owns input. Cancellation publishes cleared state before synchronous releases.
class SPARKLE_PLATFORM_API InputSystem final
{
public:
	InputSystem();
	~InputSystem();
	InputSystem(const InputSystem&) = delete;
	InputSystem& operator=(const InputSystem&) = delete;

	void ProcessDeferredEvents();
	void SubscribeToWindow(Window& window); // The window outlives this binding.
	const InputState& GetState(InputLayer layer = InputLayer::System) const noexcept;

	void BeginInputRoutingFrame(bool bInteractionDisabled, bool bTextInputActive);
	void SetViewportInputRegion(float left, float top, float right, float bottom);

	EventHandle Subscribe(InputCallback callback, InputLayer layer = InputLayer::Gameplay, DispatchMode mode = DispatchMode::Immediate);
	void Unsubscribe(EventHandle handle);

	bool SetRelativeMouseMode(bool bEnabled);
	bool IsMouseCaptured() const noexcept;

private:
	std::unique_ptr<InputSystemState> m_state;
};
