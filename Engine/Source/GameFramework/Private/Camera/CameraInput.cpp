// Turns player input into the camera's movement and look intent for one frame.

#include "GameFramework/Public/Camera/CameraInput.h"

#include "Platform/Public/Input/InputState.h"
#include "Platform/Public/Input/InputSystem.h"

#include <utility>
#include <variant>

CameraInput::CameraInput(InputSystem& inputSystem) :
	m_inputSystem(inputSystem)
{
	m_inputHandle = m_inputSystem.OnInput().Subscribe([this](const InputEvent& event) { OnInput(event); });
}

CameraInput::~CameraInput() noexcept
{
	EndMouseLook();
}

CameraInputIntent CameraInput::Collect() noexcept
{
	const InputState& inputState = m_inputSystem.GetState();
	const auto held = [&](Key primary, Key alternate)
	{
		const bool bMatches = inputState.IsKeyDown(primary) || inputState.IsKeyDown(alternate);
		return bMatches;
	};

	CameraInputIntent intent = std::exchange(m_pending, {});
	const bool bForward = held(Key::W, Key::Up);
	const bool bBackward = held(Key::S, Key::Down);
	intent.ForwardAxis = static_cast<float>(bForward) - static_cast<float>(bBackward);

	const bool bRight = held(Key::D, Key::Right);
	const bool bLeft = held(Key::A, Key::Left);
	intent.RightAxis = static_cast<float>(bRight) - static_cast<float>(bLeft);

	const bool bUp = held(Key::E, Key::Space);
	const bool bDown = held(Key::Q, Key::C);
	intent.UpAxis = static_cast<float>(bUp) - static_cast<float>(bDown);
	intent.bSprint = held(Key::LeftShift, Key::RightShift);
	return intent;
}

void CameraInput::OnInput(const InputEvent& event)
{
	const auto* button = std::get_if<MouseButtonEvent>(&event);
	const auto* key = std::get_if<KeyboardEvent>(&event);

	const bool bLookButton = button && button->Button == MouseButton::Right;
	const bool bEscape = key && key->KeyCode == Key::Escape;
	const bool bReleaseLook = bEscape && key->bPressed;
	const bool bStartLook = bLookButton && button->bPressed;
	if (bStartLook)
	{
		m_inputSystem.SetRelativeMouseMode(true);
	}
	else
	{
		const bool bHandleLook = bLookButton || bReleaseLook;
		if (bHandleLook)
		{
			EndMouseLook();
		}
		else
		{
			const auto* move = std::get_if<MouseMoveEvent>(&event);
			const bool bApplyMouseMotion = move && m_inputSystem.IsMouseCaptured();
			if (bApplyMouseMotion)
			{
				m_pending.LookDeltaX += move->Delta.X;
				m_pending.LookDeltaY += move->Delta.Y;
			}
			else
			{
				const auto* wheel = std::get_if<MouseWheelEvent>(&event);
				const bool bVerticalScroll = wheel && !wheel->bHorizontal;
				if (bVerticalScroll)
				{
					m_pending.SpeedStepCount += wheel->Delta;
				}
			}
		}
	}
}

void CameraInput::EndMouseLook() noexcept
{
	m_pending.LookDeltaX = 0.0f;
	m_pending.LookDeltaY = 0.0f;
	m_inputSystem.SetRelativeMouseMode(false);
}
