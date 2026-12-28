// The editor's immediate-mode UI session: its look, its fonts, the window input it reacts to and the frame it hands the renderer.

#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"
#include "Renderer/Public/UI/UiRenderPacket.h"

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

	void BeginFrame(bool bMouseCaptured);

	// Finishes the frame and returns it in the form the renderer draws.
	UiRenderPacket EndFrame();

private:
	void ApplyDpiScale(float dpiScale) noexcept;
	void CancelInput(InputCancellation cancellation) noexcept;

	Window& m_window;
	std::string m_iniPath;
	ScopedEventHandle m_windowEventHandle;
	ScopedEventHandle m_windowDpiScaleHandle;
	ScopedEventHandle m_windowCancellationHandle;
};
