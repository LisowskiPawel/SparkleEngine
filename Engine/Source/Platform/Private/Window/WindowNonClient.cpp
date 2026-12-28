// The borderless window's custom frame: where it can be resized and dragged.

#include "Window/WindowNativeState.h"
#include <algorithm>

void Window::SetTitleBarDragRegion(float left, float top, float right, float bottom) noexcept
{
	m_native->TitleBar = SDL_FRect{left, top, std::max(right - left, 0.0f), std::max(bottom - top, 0.0f)};
}

SDL_HitTestResult SDLCALL WindowNativeState::HitTest(SDL_Window*, const SDL_Point* point, void* userData) noexcept
{
	const auto& native = *static_cast<WindowNativeState*>(userData);
	const Window& owner = native.Owner;
	const bool bIsFullScreen = owner.IsFullScreen();
	if (bIsFullScreen)
	{
		return SDL_HITTEST_NORMAL;
	}

	const bool bIsMaximized = owner.IsMaximized();
	if (!bIsMaximized)
	{
		const UINT dpi = GetDpiForWindow(native.NativeHandle);
		const int border = GetSystemMetricsForDpi(SM_CXFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
		const bool bLeft = point->x < border;
		const auto width = owner.GetWidth();
		const bool bRight = point->x >= static_cast<int>(width) - border;
		const bool bTop = point->y < border;
		const auto height = owner.GetHeight();
		const bool bBottom = point->y >= static_cast<int>(height) - border;

		const bool bVerticalEdge = bTop || bBottom;
		if (bVerticalEdge)
		{
			const SDL_HitTestResult left = bTop ? SDL_HITTEST_RESIZE_TOPLEFT : SDL_HITTEST_RESIZE_BOTTOMLEFT;
			const SDL_HitTestResult right = bTop ? SDL_HITTEST_RESIZE_TOPRIGHT : SDL_HITTEST_RESIZE_BOTTOMRIGHT;
			const SDL_HitTestResult edge = bTop ? SDL_HITTEST_RESIZE_TOP : SDL_HITTEST_RESIZE_BOTTOM;
			const auto hitTest = bLeft ? left : bRight ? right : edge;
			return hitTest;
		}

		const bool bHorizontalEdge = bLeft || bRight;
		if (bHorizontalEdge)
		{
			const auto horizontalHit = bLeft ? SDL_HITTEST_RESIZE_LEFT : SDL_HITTEST_RESIZE_RIGHT;
			return horizontalHit;
		}
	}

	const SDL_FPoint position{static_cast<float>(point->x), static_cast<float>(point->y)};
	const auto titleBarHit = SDL_PointInRectFloat(&position, &native.TitleBar) ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
	return titleBarHit;
}
