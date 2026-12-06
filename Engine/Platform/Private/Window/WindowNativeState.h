#pragma once

#include "Window/Window.h"
#include "Window/SdlWindowInterop.h"
#include "Threading/ThreadOwnership.h"
#include <SDL3/SDL.h>
#include <Windows.h>

struct Window::NativeState final
{
	enum class ShowCommand : std::uint8_t
	{
		None,
		Restore,
		Minimize,
		Maximize
	};

	explicit NativeState(Window& owner) noexcept;
	~NativeState();
	void Initialize(std::string_view title);
	static SDL_HitTestResult SDLCALL HitTest(SDL_Window* window, const SDL_Point* point, void* userData) noexcept;
	static LRESULT CALLBACK ObserveCancellation(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR subclassId, DWORD_PTR userData) noexcept;
	static void ReportSdlFailure(const char* operation) noexcept;

	Window& Owner;
	Threading::OwnerThread Thread{"Window and SDL"};
	SDL_Window* Handle = nullptr;
	HWND NativeHandle = nullptr;
	Event<void(const SdlWindowEvent&), 16> Events;
	SdlWindowEvent* ActiveEvent = nullptr;
	SDL_FRect TitleBar{};
	bool bPublishedMinimized = false;
	float DpiScale = 0.0f;
	ShowCommand PendingShow = ShowCommand::None;
	bool bVideoInitialized = false;
	bool bChangingRelativeMode = false;
	bool bObservingCancellation = false;
};
