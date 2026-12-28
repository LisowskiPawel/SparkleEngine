// The keys and mouse buttons held down as one receiver of input sees them.

#include "Platform/Public/Input/InputState.h"

bool InputState::IsKeyDown(Key key) const noexcept
{
	const auto index = static_cast<std::size_t>(key);
	const bool bKeyDown = index < m_keys.size() && m_keys[index];
	return bKeyDown;
}
