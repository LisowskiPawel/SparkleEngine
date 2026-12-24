#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"

#include <cstdint>
#include <string>

class EditorConsolePanel;
class Window;
enum class InputCancellation : std::uint8_t;
struct SdlWindowEvent;
struct ImGuiContext;

class EditorImGuiContext final
{
public:
	explicit EditorImGuiContext(Window& window) noexcept;
	~EditorImGuiContext() noexcept;
	EditorImGuiContext(const EditorImGuiContext&) = delete;
	EditorImGuiContext& operator=(const EditorImGuiContext&) = delete;
	EditorImGuiContext(EditorImGuiContext&&) = delete;
	EditorImGuiContext& operator=(EditorImGuiContext&&) = delete;

	void Initialize(EditorConsolePanel& console);
	void UnsubscribeFromWindowEvents() noexcept;
	void BeginFrame(bool bMouseCaptured);

private:
	void ApplyDpiScale(float dpiScale) noexcept;
	void HandleWindowEvent(const SdlWindowEvent& event, EditorConsolePanel& console);
	void CancelInput(InputCancellation cancellation) noexcept;

	Window& m_window;
	ImGuiContext* m_context = nullptr;
	bool m_bPlatformInitialized = false;
	bool m_bSuppressShortcutText = false;
	std::string m_iniPath;
	ScopedEventHandle m_windowEventHandle;
	ScopedEventHandle m_windowDpiScaleHandle;
	ScopedEventHandle m_windowCancellationHandle;
};
