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
	const bool bFailed = !bSucceeded;
	if (bFailed)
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
	const auto linkedRevision = SDL_GetRevision();
	const bool bStringViewDiffers = std::string_view(linkedRevision) != SDL_REVISION;
	if (bStringViewDiffers)
	{
		throw std::runtime_error(std::string("SDL window runtime revision mismatch: ") + SDL_GetRevision());
	}

	SDL_SetMainReady();
	const bool bHintSet = SDL_SetHint(SDL_HINT_MOUSE_AUTO_CAPTURE, "0");
	RequireSdlOperation(bHintSet, "SDL disable automatic pointer capture");
	const bool bScaleSet = SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "1");
	RequireSdlOperation(bScaleSet, "SDL system-scaled relative motion");
	const bool bSpeedSet = SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SPEED_SCALE, "1");
	RequireSdlOperation(bSpeedSet, "SDL relative motion sensitivity");

	const bool bInitialized = SDL_InitSubSystem(SDL_INIT_VIDEO);
	RequireSdlOperation(bInitialized, "SDL video initialization");
	bVideoInitialized = true;

	const std::string ownedTitle(title);
	const SDL_WindowFlags flags = SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_HIGH_PIXEL_DENSITY;
	auto* const ownedTitleText = ownedTitle.c_str();
	Handle = SDL_CreateWindow(ownedTitleText, 1280, 800, flags);
	RequireSdlOperation(Handle != nullptr, "SDL native window creation");
	RequireSdlOperation(SDL_GetWindowDisplayScale(Handle) > 0.0f, "SDL initial display scale");

	const SDL_PropertiesID properties = SDL_GetWindowProperties(Handle);
	const auto windowHandle = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
	NativeHandle = static_cast<HWND>(windowHandle);
	const bool bMissingNativeHandle = NativeHandle == nullptr;
	if (bMissingNativeHandle)
	{
		throw std::runtime_error("SDL window has no Win32 presentation handle");
	}

	const bool bHitTestSet = SDL_SetWindowHitTest(Handle, HitTest, this);
	RequireSdlOperation(bHitTestSet, "SDL borderless hit testing");

	bObservingCancellation = SetWindowSubclass(NativeHandle, ObserveCancellation, 1, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
	const bool bObservationFailed = !bObservingCancellation;
	if (bObservationFailed)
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

	const bool bHasHandle = static_cast<bool>(Handle);
	if (bHasHandle)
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
	const auto error = SDL_GetError();
	SPDLOG_LOGGER_ERROR(g_windowLogger, "{}: {}", operation, error);
}

bool Window::HasValidSize() const noexcept
{
	const bool bValidSize = GetWidth() > 0 && GetHeight() > 0;
	return bValidSize;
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
