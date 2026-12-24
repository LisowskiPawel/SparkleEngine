#include "Platform/Public/Input/InputState.h"

bool InputState::IsKeyDown(Key key) const noexcept
{
	const auto index = static_cast<std::size_t>(key);
	return index < m_keys.size() && m_keys[index];
}

bool InputState::IsMouseButtonDown(MouseButton button) const noexcept
{
	const auto index = static_cast<std::size_t>(button);
	return index < m_buttons.size() && m_buttons[index];
}
