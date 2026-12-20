#include "Input/CameraInputIntentCollector.h"

#include "Input/InputEvent.h"
#include "Input/InputState.h"
#include "Input/InputSystem.h"
#include <utility>
#include <variant>

CameraInputIntentCollector::CameraInputIntentCollector(InputSystem& inputSystem) noexcept :
	m_inputSystem(inputSystem)
{
	m_inputHandle = m_inputSystem.Subscribe([this](const InputEvent& event) { std::visit([this](const auto& value) { OnInput(value); }, event); }, InputLayer::Gameplay);
}

CameraInputIntentCollector::~CameraInputIntentCollector() noexcept
{
	m_inputSystem.Unsubscribe(m_inputHandle);
	EndMouseLook();
}

CameraInputIntent CameraInputIntentCollector::Collect() noexcept
{
	const InputState& inputState = m_inputSystem.GetState(InputLayer::Gameplay);
	if (!inputState.IsMouseButtonDown(MouseButton::Right))
	{
		EndMouseLook();
	}

	const bool bForwardHeld = inputState.IsKeyDown(Key::W) || inputState.IsKeyDown(Key::Up);
	const bool bBackwardHeld = inputState.IsKeyDown(Key::S) || inputState.IsKeyDown(Key::Down);
	const bool bRightHeld = inputState.IsKeyDown(Key::D) || inputState.IsKeyDown(Key::Right);
	const bool bLeftHeld = inputState.IsKeyDown(Key::A) || inputState.IsKeyDown(Key::Left);
	const bool bUpHeld = inputState.IsKeyDown(Key::E) || inputState.IsKeyDown(Key::Space);
	const bool bDownHeld = inputState.IsKeyDown(Key::Q) || inputState.IsKeyDown(Key::C);

	auto intent = std::exchange(m_pending, {});
	intent.ForwardAxis = (bForwardHeld ? 1.0f : 0.0f) - (bBackwardHeld ? 1.0f : 0.0f);
	intent.RightAxis = (bRightHeld ? 1.0f : 0.0f) - (bLeftHeld ? 1.0f : 0.0f);
	intent.UpAxis = (bUpHeld ? 1.0f : 0.0f) - (bDownHeld ? 1.0f : 0.0f);
	intent.bSprint = inputState.IsKeyDown(Key::LeftShift) || inputState.IsKeyDown(Key::RightShift);
	return intent;
}

void CameraInputIntentCollector::OnInput(const MouseButtonEvent& event) noexcept
{
	if (event.Button == MouseButton::Right)
	{
		if (event.bPressed)
		{
			m_inputSystem.SetRelativeMouseMode(true);
		}
		else
		{
			EndMouseLook();
		}
	}
}

void CameraInputIntentCollector::OnInput(const KeyboardEvent& event) noexcept
{
	const bool bEscapePressed = event.KeyCode == Key::Escape && event.bPressed;
	if (bEscapePressed)
	{
		EndMouseLook();
	}
}

void CameraInputIntentCollector::OnInput(const MouseMoveEvent& event) noexcept
{
	if (m_inputSystem.IsMouseCaptured())
	{
		m_pending.LookDeltaX += event.Delta.X;
		m_pending.LookDeltaY += event.Delta.Y;
	}
}

void CameraInputIntentCollector::OnInput(const MouseWheelEvent& event) noexcept
{
	if (!event.bHorizontal)
	{
		m_pending.SpeedStepCount += event.Delta;
	}
}

void CameraInputIntentCollector::EndMouseLook() noexcept
{
	m_pending.LookDeltaX = 0.0f;
	m_pending.LookDeltaY = 0.0f;
	m_inputSystem.SetRelativeMouseMode(false);
}
