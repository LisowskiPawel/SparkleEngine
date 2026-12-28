// The platform state behind the application window, hidden from its public interface.

#pragma once

#include "Platform/Public/Window/Window.h"
#include "Platform/Public/Window/SdlWindowInterop.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include <SDL3/SDL.h>
#include <Windows.h>

using WindowShowCommand = bool (*)(SDL_Window*);

struct WindowNativeState final
{
	~WindowNativeState();

	void Initialize(std::string_view title);

	void ApplyWindowEvent(const SDL_Event& event) noexcept;
	void BroadcastWindowEvent(const SDL_Event& event);
	void ToggleFullscreen() noexcept;

	static SDL_HitTestResult SDLCALL HitTest(SDL_Window*, const SDL_Point*, void*) noexcept;
	static LRESULT CALLBACK ObserveCancellation(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR) noexcept;
	static void ReportSdlFailure(const char* operation) noexcept;

	Window& Owner;
	Threading::OwnerThread Thread{"Window and SDL"};
	SDL_Window* Handle = nullptr;
	HWND NativeHandle = nullptr;

	Event<void(const SdlWindowEvent&)> Events;
	WindowShowCommand PendingShow = nullptr;
	SDL_FRect TitleBar{};
	float DpiScale = 0.0f;

	std::uint64_t PointerEpoch = 0;
	std::uint64_t OtherEventEpoch = 0;

	bool bLastMinimized = false;
	bool bVideoInitialized = false;
	bool bChangingRelativeMode = false;
	bool bObservingCancellation = false;
};

// Only the input system captures the pointer.
bool SetSdlWindowRelativeMode(Window& window, bool bEnabled) noexcept;
