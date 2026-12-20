#pragma once

#include "ApplicationAPI.h"
#include "Events/EventHandle.h"
#include "Scene/Camera/CameraInputIntent.h"

class InputSystem;
struct KeyboardEvent;
struct MouseButtonEvent;
struct MouseMoveEvent;
struct MouseWheelEvent;

class CameraInputIntentCollector final
{
public:
	explicit CameraInputIntentCollector(InputSystem& inputSystem) noexcept;
	~CameraInputIntentCollector() noexcept;

	CameraInputIntentCollector(const CameraInputIntentCollector&) = delete;
	CameraInputIntentCollector& operator=(const CameraInputIntentCollector&) = delete;
	SPARKLE_APPLICATION_API CameraInputIntent Collect() noexcept;

private:
	void EndMouseLook() noexcept;
	void OnInput(const MouseButtonEvent& event) noexcept;
	void OnInput(const KeyboardEvent& event) noexcept;
	void OnInput(const MouseMoveEvent& event) noexcept;
	void OnInput(const MouseWheelEvent& event) noexcept;

	InputSystem& m_inputSystem;
	EventHandle m_inputHandle;
	CameraInputIntent m_pending;
};
