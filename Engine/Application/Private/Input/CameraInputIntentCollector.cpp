#include "Input/CameraInputIntentCollector.h"

#include "Input/InputState.h"
#include "Input/InputSystem.h"
#include <utility>
#include <variant>

CameraInputIntentCollector::CameraInputIntentCollector(InputSystem& inputSystem) :
    m_inputSystem(inputSystem)
{
	m_inputHandle = m_inputSystem.Subscribe([this](const InputEvent& event) { OnInput(event); });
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

	const auto held = [&](Key primary, Key alternate)
	{
		return inputState.IsKeyDown(primary) || inputState.IsKeyDown(alternate);
	};
	auto intent = std::exchange(m_pending, {});
	intent.ForwardAxis = static_cast<float>(held(Key::W, Key::Up)) - static_cast<float>(held(Key::S, Key::Down));
	intent.RightAxis = static_cast<float>(held(Key::D, Key::Right)) - static_cast<float>(held(Key::A, Key::Left));
	intent.UpAxis = static_cast<float>(held(Key::E, Key::Space)) - static_cast<float>(held(Key::Q, Key::C));
	intent.bSprint = held(Key::LeftShift, Key::RightShift);
	return intent;
}

void CameraInputIntentCollector::OnInput(const InputEvent& event)
{
	const auto* button = std::get_if<MouseButtonEvent>(&event);
	const auto* key = std::get_if<KeyboardEvent>(&event);
	const bool bLookButton = button && button->Button == MouseButton::Right;
	const bool bEscape = key && key->KeyCode == Key::Escape;
	const bool bReleaseLook = bEscape && key->bPressed;
	if (bLookButton && button->bPressed)
	{
		m_inputSystem.SetRelativeMouseMode(true);
	}
	else if (bLookButton || bReleaseLook)
	{
		EndMouseLook();
	}
	else if (const auto* move = std::get_if<MouseMoveEvent>(&event); move && m_inputSystem.IsMouseCaptured())
	{
		m_pending.LookDeltaX += move->Delta.X;
		m_pending.LookDeltaY += move->Delta.Y;
	}
	else if (const auto* wheel = std::get_if<MouseWheelEvent>(&event); wheel && !wheel->bHorizontal)
	{
		m_pending.SpeedStepCount += wheel->Delta;
	}
}

void CameraInputIntentCollector::EndMouseLook() noexcept
{
	m_pending.LookDeltaX = 0.0f;
	m_pending.LookDeltaY = 0.0f;
	m_inputSystem.SetRelativeMouseMode(false);
}
