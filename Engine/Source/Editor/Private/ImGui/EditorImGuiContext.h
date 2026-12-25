// Owns the editor's ImGui context and its SDL platform backend for one window.

#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"

#include <cstdint>
#include <string>

class Window;
enum class InputCancellation : std::uint8_t;

class EditorImGuiContext final
{
public:
	explicit EditorImGuiContext(Window& window);
	~EditorImGuiContext() noexcept;
	EditorImGuiContext(const EditorImGuiContext&) = delete;
	EditorImGuiContext& operator=(const EditorImGuiContext&) = delete;
	EditorImGuiContext(EditorImGuiContext&&) = delete;
	EditorImGuiContext& operator=(EditorImGuiContext&&) = delete;

	void BeginFrame(bool bMouseCaptured);

private:
	void ApplyDpiScale(float dpiScale) noexcept;
	void CancelInput(InputCancellation cancellation) noexcept;

	Window& m_window;
	std::string m_iniPath;
	ScopedEventHandle m_windowEventHandle;
	ScopedEventHandle m_windowDpiScaleHandle;
	ScopedEventHandle m_windowCancellationHandle;
};
