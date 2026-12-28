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
	return (SDL_GetWindowFlags(GetSdlWindow(*this)) & SDL_WINDOW_FULLSCREEN) != 0;
}

bool Window::IsMinimized() const noexcept
{
	return (SDL_GetWindowFlags(GetSdlWindow(*this)) & SDL_WINDOW_MINIMIZED) != 0;
}

bool Window::IsMaximized() const noexcept
{
	const SDL_WindowFlags flags = SDL_GetWindowFlags(GetSdlWindow(*this));
	return (flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)) == SDL_WINDOW_MAXIMIZED;
}

void Window::Minimize() noexcept
{
	m_native->PendingShow = SDL_MinimizeWindow;
}

void Window::ToggleMaximizeRestore() noexcept
{
	if (!IsFullScreen())
	{
		m_native->PendingShow = IsMaximized() ? SDL_RestoreWindow : SDL_MaximizeWindow;
	}
}

void Window::ApplyPendingShowCommand() noexcept
{
	const WindowShowCommand command = std::exchange(m_native->PendingShow, nullptr);
	if (command)
	{
		if (command == SDL_MinimizeWindow)
		{
			CancelInput(InputCancellation::All);
		}

		if (!command(m_native->Handle))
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
	if (!SDL_GetWindowSizeInPixels(m_native->Handle, &width, &height))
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
	if (bExtentChanged || bDpiChanged)
	{
		m_native->TitleBar = {};
	}
	if (bDpiChanged)
	{
		m_native->DpiScale = dpiScale;
		const int minimumWidth = static_cast<int>(std::lround(320.0f * dpiScale));
		const int minimumHeight = static_cast<int>(std::lround(240.0f * dpiScale));
		if (!SDL_SetWindowMinimumSize(m_native->Handle, minimumWidth, minimumHeight))
		{
			WindowNativeState::ReportSdlFailure("SDL minimum window extent");
		}

		OnDpiScaleChanged.Broadcast(dpiScale);
	}
	if (bExtentChanged || bVisibilityChanged)
	{
		OnResized.Broadcast();
	}
}
