// The application's native window: its size, display state and the events it raises for its host.

#pragma once

#include "Platform/Public/PlatformAPI.h"
#include "Core/Public/Events/Event.h"
#include <atomic>
#include <cstdint>
#include <memory>
#include <string_view>

struct SDL_Window;
struct SdlWindowEvent;
struct WindowNativeState;

enum class InputCancellation : std::uint8_t
{
	Pointer,
	All
};

// Native queries, mutation and synchronous callbacks belong to the creating main thread.
// Other threads may read the drawable dimensions only.
class SPARKLE_PLATFORM_API Window final
{
public:
	explicit Window(std::string_view windowTitle);
	~Window();

	Window(const Window&) = delete;
	Window& operator=(const Window&) = delete;

	Event<void()> OnResized;
	Event<void(float)> OnDpiScaleChanged;
	Event<void(InputCancellation)> OnInputCanceled;

	void PollEvents() noexcept;
	void WaitForEvent() noexcept;

	std::uint32_t GetWidth() const noexcept
	{
		const std::uint32_t width = m_clientWidth.load(std::memory_order_acquire);
		return width;
	}

	std::uint32_t GetHeight() const noexcept
	{
		const std::uint32_t height = m_clientHeight.load(std::memory_order_acquire);
		return height;
	}

	float GetDpiScale() const noexcept;
	bool HasValidSize() const noexcept;

	bool ShouldClose() const noexcept { return m_bShouldClose; }

	bool IsFullScreen() const noexcept;
	bool IsMinimized() const noexcept;
	bool IsMaximized() const noexcept;

	void Minimize() noexcept;
	void ToggleMaximizeRestore() noexcept;
	void RequestClose() noexcept;

	// Client coordinates of the blank title strip, excluding menus and window buttons.
	void SetTitleBarDragRegion(float left, float top, float right, float bottom) noexcept;

private:
	friend SPARKLE_PLATFORM_API void* GetWin32WindowHandle(const Window&) noexcept;
	friend SPARKLE_PLATFORM_API SDL_Window* GetSdlWindow(const Window&) noexcept;
	friend SPARKLE_PLATFORM_API Event<void(const SdlWindowEvent&)>& GetSdlWindowEvents(Window&) noexcept;
	friend bool SetSdlWindowRelativeMode(Window&, bool) noexcept;

	friend struct WindowNativeState;

	void RefreshNativeState() noexcept;
	void CancelInput(InputCancellation cancellation) noexcept;
	void ApplyPendingShowCommand() noexcept;

	std::atomic<std::uint32_t> m_clientWidth{0};
	std::atomic<std::uint32_t> m_clientHeight{0};
	bool m_bShouldClose = false;

	// Declared last so the native callbacks end before the state above.
	std::unique_ptr<WindowNativeState> m_native;
};
