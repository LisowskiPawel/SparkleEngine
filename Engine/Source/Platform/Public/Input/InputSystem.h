// Delivers the window's input to the game's subscribers while the game, not the editor's interface, has focus.

#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Core/Public/Events/Event.h"
#include "Platform/Public/Input/InputEvent.h"
#include <memory>

class InputState;
class Window;
struct InputSystemState;

// The creating thread owns input. Cancellation clears the state before it reports the releases.
class SPARKLE_PLATFORM_API InputSystem final
{
public:
	InputSystem();
	~InputSystem();

	InputSystem(const InputSystem&) = delete;
	InputSystem& operator=(const InputSystem&) = delete;

	void SubscribeToWindow(Window& window); // The window outlives this binding.

	// The keys held down while the game received input.
	const InputState& GetState() const noexcept;

	void BeginInputRoutingFrame(bool bInteractionDisabled, bool bTextInputActive);
	void SetViewportInputRegion(float left, float top, float right, float bottom);

	Event<void(const InputEvent&)>& OnInput() noexcept;

	bool SetRelativeMouseMode(bool bEnabled);
	bool IsMouseCaptured() const noexcept;

private:
	std::unique_ptr<InputSystemState> m_state;
};
