// Binds the input system to a window and owns relative mouse mode.

#include "Input/InputSystemState.h"
#include "Platform/Public/Window/SdlWindowInterop.h"
#include "Platform/Public/Window/Window.h"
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
	auto& events = GetSdlWindowEvents(window);
	m_state->WindowEventHandle = events.Subscribe([this](const SdlWindowEvent& event) { m_state->HandleWindowEvent(event); });
	m_state->WindowCancellationHandle = window.OnInputCanceled.Subscribe([this](InputCancellation scope) { m_state->Cancel(scope); });
}

const InputState& InputSystem::GetState(InputLayer layer) const noexcept
{
	const auto index = static_cast<std::size_t>(layer);
	return index < m_state->Layers.size() ? m_state->Layers[index] : m_state->Layers.front();
}

bool InputSystem::SetRelativeMouseMode(bool bEnabled)
{
	if (bEnabled == m_state->bCaptured)
	{
		return true;
	}
	if (!bEnabled)
	{
		return m_state->ReleaseRelativeMode();
	}
	Window* window = m_state->BoundWindow;
	if (window == nullptr || window->ShouldClose())
	{
		return false;
	}
	const auto epoch = m_state->PointerEpoch;
	if (!SetSdlWindowRelativeMode(*window, true))
	{
		return false;
	}
	if (epoch != m_state->PointerEpoch)
	{
		SetSdlWindowRelativeMode(*window, false);
		return false;
	}
	m_state->bCaptured = true;
	return true;
}

bool InputSystemState::ReleaseRelativeMode()
{
	return !std::exchange(bCaptured, false) || SetSdlWindowRelativeMode(*BoundWindow, false);
}

bool InputSystem::IsMouseCaptured() const noexcept
{
	return m_state->bCaptured;
}
