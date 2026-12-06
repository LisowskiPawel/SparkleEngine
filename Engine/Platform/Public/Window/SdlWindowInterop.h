#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Events/Event.h"

class Window;
struct SDL_Window;
union SDL_Event;

// Borrowed only during synchronous delivery; SDL owns any text storage.
// Cancellation invalidates the remaining delivery of an interrupted input event.
struct SdlWindowEvent final
{
	const SDL_Event& Value;

	bool IsCanceled() const noexcept { return m_bCanceled; }

	SdlWindowEvent(const SdlWindowEvent&) = delete;
	SdlWindowEvent& operator=(const SdlWindowEvent&) = delete;

private:
	friend class Window;

	SdlWindowEvent(const SDL_Event& value, SdlWindowEvent* previous) noexcept :
	    Value(value),
	    m_previous(previous)
	{
	}

	SdlWindowEvent* m_previous;
	bool m_bCanceled = false;
};

SPARKLE_PLATFORM_API SDL_Window* GetSdlWindow(const Window& window) noexcept;
SPARKLE_PLATFORM_API Event<void(const SdlWindowEvent&), 16>& GetSdlWindowEvents(Window& window) noexcept;
SPARKLE_PLATFORM_API bool SetSdlWindowRelativeMode(Window& window, bool bEnabled) noexcept;
