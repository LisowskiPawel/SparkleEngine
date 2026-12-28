// The native window's lifetime, from creation to destruction, and access to its native handles.

#include "Window/WindowNativeState.h"
#include "Core/Public/Diagnostics/Logger.h"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_revision.h>
#include <CommCtrl.h>
#include <stdexcept>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_windowLogger, "Window");

static void RequireSdlOperation(bool bSucceeded, const char* operation)
{
	if (!bSucceeded)
	{
		throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
	}
}

Window::Window(std::string_view windowTitle) :
	m_native(std::make_unique<WindowNativeState>(*this))
{
	m_native->Initialize(windowTitle);
	RefreshNativeState();
}

Window::~Window() = default;

void WindowNativeState::Initialize(std::string_view title)
{
	if (std::string_view(SDL_GetRevision()) != SDL_REVISION)
	{
		throw std::runtime_error(std::string("SDL window runtime revision mismatch: ") + SDL_GetRevision());
	}

	SDL_SetMainReady();
	RequireSdlOperation(SDL_SetHint(SDL_HINT_MOUSE_AUTO_CAPTURE, "0"), "SDL disable automatic pointer capture");
	RequireSdlOperation(SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "1"), "SDL system-scaled relative motion");
	RequireSdlOperation(SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SPEED_SCALE, "1"), "SDL relative motion sensitivity");
	RequireSdlOperation(SDL_InitSubSystem(SDL_INIT_VIDEO), "SDL video initialization");
	bVideoInitialized = true;

	const std::string ownedTitle(title);
	const SDL_WindowFlags flags = SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_HIGH_PIXEL_DENSITY;
	Handle = SDL_CreateWindow(ownedTitle.c_str(), 1280, 800, flags);
	RequireSdlOperation(Handle != nullptr, "SDL native window creation");
	RequireSdlOperation(SDL_GetWindowDisplayScale(Handle) > 0.0f, "SDL initial display scale");

	const SDL_PropertiesID properties = SDL_GetWindowProperties(Handle);
	NativeHandle = static_cast<HWND>(SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
	if (NativeHandle == nullptr)
	{
		throw std::runtime_error("SDL window has no Win32 presentation handle");
	}

	RequireSdlOperation(SDL_SetWindowHitTest(Handle, HitTest, this), "SDL borderless hit testing");
	bObservingCancellation = SetWindowSubclass(NativeHandle, ObserveCancellation, 1, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
	if (!bObservingCancellation)
	{
		throw std::runtime_error("Win32 window cancellation observer installation failed");
	}
}

WindowNativeState::~WindowNativeState()
{
	Thread.AssertAccess();
	if (bObservingCancellation)
	{
		RemoveWindowSubclass(NativeHandle, ObserveCancellation, 1);
	}
	if (Handle)
	{
		SDL_DestroyWindow(Handle);
	}
	if (bVideoInitialized)
	{
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
	}
}

void WindowNativeState::ReportSdlFailure(const char* operation) noexcept
{
	SPDLOG_LOGGER_ERROR(g_windowLogger, "{}: {}", operation, SDL_GetError());
}

bool Window::HasValidSize() const noexcept
{
	return GetWidth() > 0 && GetHeight() > 0;
}

void* GetWin32WindowHandle(const Window& window) noexcept
{
	return window.m_native->NativeHandle;
}

SDL_Window* GetSdlWindow(const Window& window) noexcept
{
	window.m_native->Thread.AssertAccess();
	return window.m_native->Handle;
}

Event<void(const SdlWindowEvent&)>& GetSdlWindowEvents(Window& window) noexcept
{
	window.m_native->Thread.AssertAccess();
	return window.m_native->Events;
}
