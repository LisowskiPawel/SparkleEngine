// Turns keyboard and mouse input into one frame of camera intent: WASD/QE movement, right-button look and wheel speed steps.

#pragma once

#include "Core/Public/Events/EventHandle.h"
#include "GameFramework/Public/GameFrameworkAPI.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"
#include "Platform/Public/Input/InputEvent.h"

class InputSystem;

class SPARKLE_GAMEFRAMEWORK_API CameraInput final
{
public:
	// The input system outlives this binding.
	explicit CameraInput(InputSystem& inputSystem);
	~CameraInput() noexcept;

	CameraInput(const CameraInput&) = delete;
	CameraInput& operator=(const CameraInput&) = delete;

	// Returns the intent gathered since the previous call.
	CameraInputIntent Collect() noexcept;

private:
	void EndMouseLook() noexcept;
	void OnInput(const InputEvent& event);

	InputSystem& m_inputSystem;
	EventHandle m_inputHandle;
	CameraInputIntent m_pending;
};
