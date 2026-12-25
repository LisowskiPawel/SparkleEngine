// The window's event pump: reacts to system events and withdraws input that is no longer valid.

#include "Window/WindowNativeState.h"
#include <CommCtrl.h>
#include <utility>

void Window::CancelInput(InputCancellation cancellation) noexcept
{
	// Each host owns one SDL window and its process-wide input queue.
	++m_native->PointerEpoch;
	SDL_FlushEvents(SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_WHEEL);
	if (cancellation == InputCancellation::All)
	{
		++m_native->OtherEventEpoch;
		SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_TEXT_EDITING_CANDIDATES);
	}
	OnInputCanceled.Broadcast(cancellation);
}

void Window::RequestClose() noexcept
{
	m_native->Thread.AssertAccess();
	if (!std::exchange(m_bShouldClose, true))
	{
		CancelInput(InputCancellation::All);
	}
}

SdlWindowEvent::SdlWindowEvent(const SDL_Event& value, const std::uint64_t& epoch) noexcept :
	Value(value),
	m_currentEpoch(epoch),
	m_epoch(epoch)
{
}

void Window::NativeState::ToggleFullscreen() noexcept
{
	if (!SDL_SetWindowFullscreen(Handle, !Owner.IsFullScreen()))
	{
		ReportSdlFailure("SDL fullscreen transition");
	}

	Owner.RefreshNativeState();
}

void Window::NativeState::ApplyWindowEvent(const SDL_Event& event) noexcept
{
	const bool bInterruptsInput = event.type == SDL_EVENT_WINDOW_FOCUS_LOST || event.type == SDL_EVENT_WINDOW_MINIMIZED;
	const bool bNewKeyPress = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
	if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
	{
		Owner.RequestClose();
	}
	else if (bInterruptsInput)
	{
		Owner.CancelInput(InputCancellation::All);
	}
	else if (bNewKeyPress)
	{
		const bool bAltReturn = event.key.key == SDLK_RETURN && (event.key.mod & SDL_KMOD_ALT) != 0;
		if (event.key.key == SDLK_F11 || bAltReturn)
		{
			ToggleFullscreen();
		}
	}
}

void Window::NativeState::PublishWindowEvent(const SDL_Event& event)
{
	const bool bPointer = event.type >= SDL_EVENT_MOUSE_MOTION && event.type <= SDL_EVENT_MOUSE_WHEEL;
	const std::uint64_t& epoch = bPointer ? PointerEpoch : OtherEventEpoch;
	Events.Broadcast(SdlWindowEvent{event, epoch});
}

void Window::PollEvents() noexcept
{
	m_native->Thread.AssertAccess();
	ApplyPendingShowCommand();

	SDL_Event event;
	bool bRefresh = true;
	while (SDL_PollEvent(&event))
	{
		if (event.type == SDL_EVENT_QUIT)
		{
			RequestClose();
			continue;
		}
		if (SDL_GetWindowFromEvent(&event) != m_native->Handle)
		{
			continue;
		}

		const bool bWindowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
		if (std::exchange(bRefresh, false) || bWindowEvent)
		{
			RefreshNativeState();
		}

		m_native->ApplyWindowEvent(event);
		m_native->PublishWindowEvent(event);
	}
}

void Window::WaitForEvent() noexcept
{
	m_native->Thread.AssertAccess();
	if (!SDL_WaitEvent(nullptr))
	{
		NativeState::ReportSdlFailure("SDL event wait");
		RequestClose();
	}
}

bool SetSdlWindowRelativeMode(Window& window, bool bEnabled) noexcept
{
	Window::NativeState& native = *window.m_native;
	SDL_Window* handle = GetSdlWindow(window);
	if (bEnabled && SDL_GetKeyboardFocus() != handle)
	{
		return false;
	}

	const bool bPrevious = std::exchange(native.bChangingRelativeMode, true);
	const bool bSucceeded = SDL_SetWindowRelativeMouseMode(handle, bEnabled);
	native.bChangingRelativeMode = bPrevious;
	if (!bSucceeded)
	{
		Window::NativeState::ReportSdlFailure("SDL relative mouse mode");
		if (!bEnabled)
		{
			window.RequestClose();
		}
	}

	return bSucceeded;
}

LRESULT CALLBACK Window::NativeState::ObserveCancellation(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR subclassId, DWORD_PTR userData) noexcept
{
	auto& native = *reinterpret_cast<NativeState*>(userData);
	const bool bLostCapture = message == WM_CAPTURECHANGED && reinterpret_cast<HWND>(lParam) != window;
	const bool bInterruptedCapture = bLostCapture && !native.bChangingRelativeMode;
	if (message == WM_CANCELMODE || bInterruptedCapture)
	{
		native.Owner.CancelInput(InputCancellation::Pointer);
	}
	if (message == WM_ENTERMENULOOP || message == WM_ENTERSIZEMOVE)
	{
		native.Owner.CancelInput(InputCancellation::All);
	}
	if (message == WM_NCDESTROY)
	{
		native.bObservingCancellation = false;
		RemoveWindowSubclass(window, ObserveCancellation, subclassId);
	}

	return DefSubclassProc(window, message, wParam, lParam);
}
