#include "PCH.h"
#include "Core/Public/Input/InputState.h"

#include <utility>

static bool IsDown(ButtonState state) noexcept
{
	return state == ButtonState::Pressed || state == ButtonState::Held;
}

InputState::InputState() = default;

InputState::~InputState() = default;

InputState::InputState(InputState&&) noexcept = default;

InputState& InputState::operator=(InputState&&) noexcept = default;

bool InputState::IsKeyDown(Key key) const noexcept
{
	return IsDown(GetKeyState(key));
}

bool InputState::IsKeyPressed(Key key) const noexcept
{
	return GetKeyState(key) == ButtonState::Pressed;
}

ButtonState InputState::GetKeyState(Key key) const noexcept
{
	const std::size_t index = static_cast<std::size_t>(key);
	if (index >= kKeyCount)
	{
		return ButtonState::Up;
	}

	return m_keyStates[index];
}

bool InputState::IsMouseButtonDown(MouseButton button) const noexcept
{
	return IsDown(GetMouseButtonState(button));
}

ButtonState InputState::GetMouseButtonState(MouseButton button) const noexcept
{
	const std::size_t index = static_cast<std::size_t>(button);
	if (index >= kMouseButtonCount)
	{
		return ButtonState::Up;
	}

	return m_mouseButtonStates[index];
}

MousePosition InputState::GetMousePosition() const noexcept
{
	return m_mousePosition;
}

ModifierFlags InputState::GetModifiers() const noexcept
{
	return m_modifiers;
}

void InputState::SetKeyState(Key key, ButtonState state) noexcept
{
	const std::size_t index = static_cast<std::size_t>(key);
	if (index < kKeyCount)
	{
		m_keyStates[index] = state;
	}
}

void InputState::SetMouseButtonState(MouseButton button, ButtonState state) noexcept
{
	const std::size_t index = static_cast<std::size_t>(button);
	if (index < kMouseButtonCount)
	{
		m_mouseButtonStates[index] = state;
	}
}

void InputState::SetMousePosition(float x, float y) noexcept
{
	m_mousePosition.X = x;
	m_mousePosition.Y = y;
}

void InputState::SetModifiers(ModifierFlags modifiers) noexcept
{
	m_modifiers = modifiers;
}

void InputState::BeginFrame() noexcept
{
	AdvanceButtonStates(m_keyStates);
	AdvanceButtonStates(m_mouseButtonStates);
}

InputState InputState::ExtractPointerState() noexcept
{
	InputState canceled;
	canceled.m_mouseButtonStates = std::exchange(m_mouseButtonStates, {});
	canceled.m_mousePosition = m_mousePosition;
	canceled.m_modifiers = m_modifiers;
	return canceled;
}

void InputState::AdvanceButtonStates(std::span<ButtonState> states) noexcept
{
	for (ButtonState& state : states)
	{
		if (state == ButtonState::Pressed)
		{
			state = ButtonState::Held;
		}
		else if (state == ButtonState::Released)
		{
			state = ButtonState::Up;
		}
	}
}
