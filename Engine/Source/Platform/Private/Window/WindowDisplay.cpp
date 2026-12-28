// The window's display state: size, DPI scale and show state, with notifications when they change.

#include "Window/WindowNativeState.h"
#include <algorithm>
#include <cmath>
#include <utility>

float Window::GetDpiScale() const noexcept
{
	return m_native->DpiScale;
}

bool Window::IsFullScreen() const noexcept
{
	const auto sdlWindow = GetSdlWindow(*this);
	const bool bFullScreen = (SDL_GetWindowFlags(sdlWindow) & SDL_WINDOW_FULLSCREEN) != 0;
	return bFullScreen;
}

bool Window::IsMinimized() const noexcept
{
	const auto sdlWindow = GetSdlWindow(*this);
	const bool bMinimized = (SDL_GetWindowFlags(sdlWindow) & SDL_WINDOW_MINIMIZED) != 0;
	return bMinimized;
}

bool Window::IsMaximized() const noexcept
{
	const auto sdlWindow = GetSdlWindow(*this);
	const SDL_WindowFlags flags = SDL_GetWindowFlags(sdlWindow);
	const bool bMaximized = (flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)) == SDL_WINDOW_MAXIMIZED;
	return bMaximized;
}

void Window::Minimize() noexcept
{
	m_native->PendingShow = SDL_MinimizeWindow;
}

void Window::ToggleMaximizeRestore() noexcept
{
	const bool bIsFullScreen = IsFullScreen();
	if (!bIsFullScreen)
	{
		m_native->PendingShow = IsMaximized() ? SDL_RestoreWindow : SDL_MaximizeWindow;
	}
}

void Window::ApplyPendingShowCommand() noexcept
{
	const WindowShowCommand command = std::exchange(m_native->PendingShow, nullptr);
	const bool bHasCommand = static_cast<bool>(command);
	if (bHasCommand)
	{
		const bool bCommandMatches = command == SDL_MinimizeWindow;
		if (bCommandMatches)
		{
			CancelInput(InputCancellation::All);
		}

		const bool bCommand = command(m_native->Handle);
		if (!bCommand)
		{
			WindowNativeState::ReportSdlFailure("SDL window show state");
		}

		RefreshNativeState();
	}
}

void Window::RefreshNativeState() noexcept
{
	int width = 0;
	int height = 0;
	const bool bSDLGetWindowSizeInPixels = static_cast<bool>(SDL_GetWindowSizeInPixels(m_native->Handle, &width, &height));
	if (!bSDLGetWindowSizeInPixels)
	{
		WindowNativeState::ReportSdlFailure("SDL drawable size");
		RequestClose();
		return;
	}

	const float dpiScale = SDL_GetWindowDisplayScale(m_native->Handle);
	const bool bDpiChanged = dpiScale > 0.0f && dpiScale != m_native->DpiScale;
	const auto pixelWidth = static_cast<std::uint32_t>(std::max(width, 0));
	const auto pixelHeight = static_cast<std::uint32_t>(std::max(height, 0));
	const bool bExtentChanged = GetWidth() != pixelWidth || GetHeight() != pixelHeight;
	const bool bMinimized = IsMinimized();
	const bool bVisibilityChanged = bMinimized != std::exchange(m_native->bLastMinimized, bMinimized);

	m_clientWidth.store(pixelWidth, std::memory_order_release);
	m_clientHeight.store(pixelHeight, std::memory_order_release);

	const bool bResizeRequested = bExtentChanged || bDpiChanged;
	if (bResizeRequested)
	{
		m_native->TitleBar = {};
	}

	if (bDpiChanged)
	{
		m_native->DpiScale = dpiScale;
		const auto rounded = std::lround(320.0f * dpiScale);
		const int minimumWidth = static_cast<int>(rounded);
		const auto roundedHeight = std::lround(240.0f * dpiScale);
		const int minimumHeight = static_cast<int>(roundedHeight);
		const bool bSDLSetWindowMinimumSize = SDL_SetWindowMinimumSize(m_native->Handle, minimumWidth, minimumHeight);
		if (!bSDLSetWindowMinimumSize)
		{
			WindowNativeState::ReportSdlFailure("SDL minimum window extent");
		}

		OnDpiScaleChanged.Broadcast(dpiScale);
	}

	const bool bUpdatePresentation = bExtentChanged || bVisibilityChanged;
	if (bUpdatePresentation)
	{
		OnResized.Broadcast();
	}
}
