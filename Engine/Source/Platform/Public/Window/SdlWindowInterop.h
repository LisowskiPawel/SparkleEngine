// Lets modules that integrate SDL themselves reach the window's SDL handle and raw events.

#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Core/Public/Events/Event.h"
#include <cstdint>

class Window;
struct SDL_Window;
struct WindowNativeState;
union SDL_Event;

// The SDL payload is borrowed during synchronous delivery.
struct SdlWindowEvent final
{
	const SDL_Event& Value;

	bool IsCanceled() const noexcept
	{
		const bool bCanceled = m_epoch != m_currentEpoch;
		return bCanceled;
	}

	SdlWindowEvent(const SdlWindowEvent&) = delete;
	SdlWindowEvent& operator=(const SdlWindowEvent&) = delete;

private:
	friend struct WindowNativeState;

	SdlWindowEvent(const SDL_Event& value, const std::uint64_t& epoch) noexcept;

	const std::uint64_t& m_currentEpoch;
	std::uint64_t m_epoch;
};

SPARKLE_PLATFORM_API SDL_Window* GetSdlWindow(const Window& window) noexcept;
SPARKLE_PLATFORM_API Event<void(const SdlWindowEvent&)>& GetSdlWindowEvents(Window& window) noexcept;
