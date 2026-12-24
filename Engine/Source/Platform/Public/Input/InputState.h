#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Platform/Public/Input/InputEvent.h"
#include <bitset>

class SPARKLE_PLATFORM_API InputState final
{
public:
	bool IsKeyDown(Key key) const noexcept;
	bool IsMouseButtonDown(MouseButton button) const noexcept;

private:
	friend class InputSystem;

	std::bitset<static_cast<std::size_t>(Key::Count)> m_keys;
	std::bitset<static_cast<std::size_t>(MouseButton::Count)> m_buttons;
	MousePosition m_position;
};
