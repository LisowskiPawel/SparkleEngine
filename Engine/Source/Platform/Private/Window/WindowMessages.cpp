// The window's event pump: reacts to system events and withdraws input that is no longer valid.

#include "Window/WindowNativeState.h"
#include <CommCtrl.h>
#include <utility>

void Window::CancelInput(InputCancellation cancellation) noexcept
{
	// Each host owns one SDL window and its process-wide input queue.
	++m_native->PointerEpoch;
	SDL_FlushEvents(SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_WHEEL);

	const bool bIsAll = cancellation == InputCancellation::All;
	if (bIsAll)
	{
		++m_native->OtherEventEpoch;
		SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_TEXT_EDITING_CANDIDATES);
	}

	OnInputCanceled.Broadcast(cancellation);
}

void Window::RequestClose() noexcept
{
	m_native->Thread.AssertAccess();
	const bool bFirstCloseRequest = !std::exchange(m_bShouldClose, true);
	if (bFirstCloseRequest)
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

void WindowNativeState::ToggleFullscreen() noexcept
{
	const bool bToggleFailed = !SDL_SetWindowFullscreen(Handle, !Owner.IsFullScreen());
	if (bToggleFailed)
	{
		ReportSdlFailure("SDL fullscreen transition");
	}

	Owner.RefreshNativeState();
}

void WindowNativeState::ApplyWindowEvent(const SDL_Event& event) noexcept
{
	const bool bInterruptsInput = event.type == SDL_EVENT_WINDOW_FOCUS_LOST || event.type == SDL_EVENT_WINDOW_MINIMIZED;
	const bool bNewKeyPress = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
	const bool bTypeMatches = event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED;
	if (bTypeMatches)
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
		const bool bToggleFullscreen = event.key.key == SDLK_F11 || bAltReturn;
		if (bToggleFullscreen)
		{
			ToggleFullscreen();
		}
	}
}

void WindowNativeState::BroadcastWindowEvent(const SDL_Event& event)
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
		const bool bTypeMatches = event.type == SDL_EVENT_QUIT;
		if (bTypeMatches)
		{
			RequestClose();
			continue;
		}

		const bool bSDLGetWindowFromEventDiffers = SDL_GetWindowFromEvent(&event) != m_native->Handle;
		if (bSDLGetWindowFromEventDiffers)
		{
			continue;
		}

		const bool bWindowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
		const bool bRefreshRequested = std::exchange(bRefresh, false) || bWindowEvent;
		if (bRefreshRequested)
		{
			RefreshNativeState();
		}

		m_native->ApplyWindowEvent(event);
		m_native->BroadcastWindowEvent(event);
	}
}

void Window::WaitForEvent() noexcept
{
	m_native->Thread.AssertAccess();
	const bool bWaitFailed = !SDL_WaitEvent(nullptr);
	if (bWaitFailed)
	{
		WindowNativeState::ReportSdlFailure("SDL event wait");
		RequestClose();
	}
}

bool SetSdlWindowRelativeMode(Window& window, bool bEnabled) noexcept
{
	WindowNativeState& native = *window.m_native;
	SDL_Window* handle = GetSdlWindow(window);
	const bool bNeedsFocus = bEnabled && SDL_GetKeyboardFocus() != handle;
	if (bNeedsFocus)
	{
		return false;
	}

	const bool bPrevious = std::exchange(native.bChangingRelativeMode, true);
	const bool bSucceeded = SDL_SetWindowRelativeMouseMode(handle, bEnabled);
	native.bChangingRelativeMode = bPrevious;

	const bool bFailed = !bSucceeded;
	if (bFailed)
	{
		WindowNativeState::ReportSdlFailure("SDL relative mouse mode");
		const bool bDisabled = !bEnabled;
		if (bDisabled)
		{
			window.RequestClose();
		}
	}

	return bSucceeded;
}

LRESULT CALLBACK WindowNativeState::ObserveCancellation(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR subclassId, DWORD_PTR userData) noexcept
{
	auto& native = *reinterpret_cast<WindowNativeState*>(userData);
	const bool bLostCapture = message == WM_CAPTURECHANGED && reinterpret_cast<HWND>(lParam) != window;
	const bool bInterruptedCapture = bLostCapture && !native.bChangingRelativeMode;
	const bool bCancelCapture = message == WM_CANCELMODE || bInterruptedCapture;
	if (bCancelCapture)
	{
		native.Owner.CancelInput(InputCancellation::Pointer);
	}

	const bool bEnterModalLoop = message == WM_ENTERMENULOOP || message == WM_ENTERSIZEMOVE;
	if (bEnterModalLoop)
	{
		native.Owner.CancelInput(InputCancellation::All);
	}

	const bool bMessageMatches = message == WM_NCDESTROY;
	if (bMessageMatches)
	{
		native.bObservingCancellation = false;
		RemoveWindowSubclass(window, ObserveCancellation, subclassId);
	}

	auto observeCancellation = DefSubclassProc(window, message, wParam, lParam);
	return observeCancellation;
}
