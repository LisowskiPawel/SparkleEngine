#pragma once

#include "ApplicationAPI.h"
#include "Events/EventHandle.h"
#include "Scene/Camera/CameraInputIntent.h"

class InputSystem;
class Window;
struct KeyboardEvent;
struct MouseButtonEvent;
struct MouseMoveEvent;
struct MouseWheelEvent;

class CameraInputIntentCollector final
{
public:
	CameraInputIntentCollector(InputSystem& inputSystem, Window& window) noexcept;
	~CameraInputIntentCollector() noexcept;

	CameraInputIntentCollector(const CameraInputIntentCollector&) = delete;
	CameraInputIntentCollector& operator=(const CameraInputIntentCollector&) = delete;
	CameraInputIntent Collect() noexcept;
	SPARKLE_APPLICATION_API CameraInputIntent Collect(float aspectRatio) noexcept;
	void EndMouseLook() noexcept;

private:
	void OnInput(const MouseButtonEvent& event) noexcept;
	void OnInput(const KeyboardEvent& event) noexcept;
	void OnInput(const MouseMoveEvent& event) noexcept;
	void OnInput(const MouseWheelEvent& event) noexcept;

	InputSystem& m_inputSystem;
	Window& m_window;
	EventHandle m_inputHandle;
	float m_lookDeltaX = 0.0f;
	float m_lookDeltaY = 0.0f;
	float m_speedStepCount = 0.0f;
};
