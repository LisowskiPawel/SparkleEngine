// Binds the input system to a window and owns relative mouse mode.

#include "Input/InputSystemState.h"
#include "Window/WindowNativeState.h"
#include <utility>

InputSystem::InputSystem() :
	m_state(std::make_unique<InputSystemState>())
{
}

InputSystem::~InputSystem()
{
	m_state->WindowEventHandle.reset();
	m_state->WindowCancellationHandle.reset();
	m_state->ReleaseRelativeMode();
}

void InputSystem::SubscribeToWindow(Window& window)
{
	m_state->Cancel(InputCancellation::All);
	m_state->WindowEventHandle.reset();
	m_state->WindowCancellationHandle.reset();

	m_state->BoundWindow = &window;
	Event<void(const SdlWindowEvent&)>& events = GetSdlWindowEvents(window);
	m_state->WindowEventHandle = events.Subscribe([this](const SdlWindowEvent& event) { m_state->HandleWindowEvent(event); });
	m_state->WindowCancellationHandle = window.OnInputCanceled.Subscribe([this](InputCancellation scope) { m_state->Cancel(scope); });
}

Event<void(const InputEvent&)>& InputSystem::OnInput() noexcept
{
	return m_state->GameInput;
}

const InputState& InputSystem::GetState() const noexcept
{
	return m_state->GameHeld;
}

bool InputSystem::SetRelativeMouseMode(bool bEnabled)
{
	const bool bEnabledMatches = bEnabled == m_state->bCaptured;
	if (bEnabledMatches)
	{
		return true;
	}

	if (!bEnabled)
	{
		const bool bSetRelativeMouseMode = m_state->ReleaseRelativeMode();
		return bSetRelativeMouseMode;
	}

	Window* window = m_state->BoundWindow;
	const bool bWindowUnavailable = window == nullptr || window->ShouldClose();
	if (bWindowUnavailable)
	{
		return false;
	}

	const std::uint64_t epoch = m_state->PointerEpoch;
	const bool bSetSdlWindowRelativeMode = SetSdlWindowRelativeMode(*window, true);
	if (!bSetSdlWindowRelativeMode)
	{
		return false;
	}

	const bool bEpochDiffers = epoch != m_state->PointerEpoch;
	if (bEpochDiffers)
	{
		SetSdlWindowRelativeMode(*window, false);
		return false;
	}

	m_state->bCaptured = true;
	return true;
}

bool InputSystemState::ReleaseRelativeMode()
{
	const bool bReleaseRelativeMode = !std::exchange(bCaptured, false) || SetSdlWindowRelativeMode(*BoundWindow, false);
	return bReleaseRelativeMode;
}

bool InputSystem::IsMouseCaptured() const noexcept
{
	return m_state->bCaptured;
}
