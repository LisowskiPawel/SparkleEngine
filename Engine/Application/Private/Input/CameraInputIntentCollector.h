#pragma once

#include "ApplicationAPI.h"
#include "Input/InputEvent.h"
#include "Events/EventHandle.h"
#include "Scene/Camera/CameraInputIntent.h"

class InputSystem;

class CameraInputIntentCollector final
{
public:
	explicit CameraInputIntentCollector(InputSystem& inputSystem);
	~CameraInputIntentCollector() noexcept;

	CameraInputIntentCollector(const CameraInputIntentCollector&) = delete;
	CameraInputIntentCollector& operator=(const CameraInputIntentCollector&) = delete;
	SPARKLE_APPLICATION_API CameraInputIntent Collect() noexcept;

private:
	void EndMouseLook() noexcept;
	void OnInput(const InputEvent& event);

	InputSystem& m_inputSystem;
	EventHandle m_inputHandle;
	CameraInputIntent m_pending;
};
