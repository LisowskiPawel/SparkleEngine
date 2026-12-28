// The keys and mouse buttons held down as one receiver of input sees them.

#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Platform/Public/Input/InputEvent.h"
#include <bitset>

class SPARKLE_PLATFORM_API InputState final
{
public:
	bool IsKeyDown(Key key) const noexcept;

private:
	friend struct InputSystemState;

	std::bitset<static_cast<std::size_t>(Key::Count)> m_keys;
	std::bitset<static_cast<std::size_t>(MouseButton::Count)> m_buttons;
};
