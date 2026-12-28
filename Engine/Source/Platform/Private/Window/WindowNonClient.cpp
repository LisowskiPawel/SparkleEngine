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
	if (owner.IsFullScreen())
	{
		return SDL_HITTEST_NORMAL;
	}

	if (!owner.IsMaximized())
	{
		const UINT dpi = GetDpiForWindow(native.NativeHandle);
		const int border = GetSystemMetricsForDpi(SM_CXFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
		const bool bLeft = point->x < border;
		const bool bRight = point->x >= static_cast<int>(owner.GetWidth()) - border;
		const bool bTop = point->y < border;
		const bool bBottom = point->y >= static_cast<int>(owner.GetHeight()) - border;
		if (bTop || bBottom)
		{
			const SDL_HitTestResult left = bTop ? SDL_HITTEST_RESIZE_TOPLEFT : SDL_HITTEST_RESIZE_BOTTOMLEFT;
			const SDL_HitTestResult right = bTop ? SDL_HITTEST_RESIZE_TOPRIGHT : SDL_HITTEST_RESIZE_BOTTOMRIGHT;
			const SDL_HitTestResult edge = bTop ? SDL_HITTEST_RESIZE_TOP : SDL_HITTEST_RESIZE_BOTTOM;
			return bLeft ? left : bRight ? right : edge;
		}
		if (bLeft || bRight)
		{
			return bLeft ? SDL_HITTEST_RESIZE_LEFT : SDL_HITTEST_RESIZE_RIGHT;
		}
	}

	const SDL_FPoint position{static_cast<float>(point->x), static_cast<float>(point->y)};
	return SDL_PointInRectFloat(&position, &native.TitleBar) ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
}
