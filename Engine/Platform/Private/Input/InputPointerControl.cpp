#include "PCH.h"
#include "Input/InputSystemState.h"
#include "Window/Window.h"
#include "Window/SdlWindowInterop.h"

#include <utility>

bool InputSystem::SetRelativeMouseMode(bool bEnabled)
{
	if (!bEnabled)
	{
		return m_state->ReleaseRelativeMode();
	}
	if (m_state->MouseCaptureLayer)
	{
		return true;
	}
	Window* window = m_state->BoundWindow;
	if (window == nullptr || window->ShouldClose())
	{
		return false;
	}
	State::PointerAction action(m_state->ActivePointerAction);
	if (!SetSdlWindowRelativeMode(*window, true))
	{
		return false;
	}
	if (action.bCanceled)
	{
		State::DisableNativeRelativeMode(*window);
		return false;
	}
	m_state->MouseCaptureLayer = m_state->FocusRouter.GetActiveTargetLayer();
	return true;
}

bool InputSystem::State::ReleaseRelativeMode()
{
	const auto capturedLayer = std::exchange(MouseCaptureLayer, std::nullopt);
	return !capturedLayer || DisableNativeRelativeMode(*BoundWindow);
}

bool InputSystem::State::DisableNativeRelativeMode(Window& window)
{
	if (SetSdlWindowRelativeMode(window, false))
	{
		return true;
	}
	// Stop admitting camera work if native recovery failed; retain the owning SDL diagnostic.
	window.RequestClose();
	return false;
}

bool InputSystem::IsMouseCaptured() const noexcept
{
	return m_state->MouseCaptureLayer.has_value();
}
