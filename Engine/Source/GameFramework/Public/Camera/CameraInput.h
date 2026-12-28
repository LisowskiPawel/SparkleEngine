// Turns player input into the camera's movement and look intent for one frame.

#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"
#include "GameFramework/Public/Camera/CameraNavigation.h"
#include "GameFramework/Public/GameFrameworkAPI.h"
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
	CameraInputIntent m_pending;
	ScopedEventHandle m_inputHandle;
};
