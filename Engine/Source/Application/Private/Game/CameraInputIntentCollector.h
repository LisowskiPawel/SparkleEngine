#pragma once

#include "Application/Public/ApplicationAPI.h"
#include "Platform/Public/Input/InputEvent.h"
#include "Core/Public/Events/EventHandle.h"
#include "GameFramework/Public/Scene/Camera/CameraInputIntent.h"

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
