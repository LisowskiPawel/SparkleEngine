#include "Input/InputSystemState.h"
#include "Window/SdlWindowInterop.h"
#include "Window/Window.h"
#include <utility>

InputSystem::InputSystem() :
    m_state(std::make_unique<State>())
{
}

InputSystem::~InputSystem()
{
	m_state->WindowEventHandle.Reset();
	m_state->WindowCancellationHandle.Reset();
	m_state->ReleaseRelativeMode();
}

void InputSystem::SubscribeToWindow(Window& window)
{
	m_state->Cancel(InputCancellation::All);
	m_state->WindowEventHandle.Reset();
	m_state->WindowCancellationHandle.Reset();
	m_state->BoundWindow = &window;
	auto& events = GetSdlWindowEvents(window);
	m_state->WindowEventHandle = ScopedEventHandle(events, events.Add([this](const SdlWindowEvent& event) { m_state->HandleWindowEvent(event); }));
	auto& canceled = window.OnInputCanceled;
	m_state->WindowCancellationHandle = ScopedEventHandle(canceled, canceled.Add([this](InputCancellation scope) { m_state->Cancel(scope); }));
}

const InputState& InputSystem::GetState(InputLayer layer) const noexcept
{
	const auto index = static_cast<std::size_t>(layer);
	return index < m_state->Layers.size() ? m_state->Layers[index] : m_state->Layers.front();
}

bool InputSystem::SetRelativeMouseMode(bool bEnabled)
{
	if (!bEnabled)
	{
		return m_state->ReleaseRelativeMode();
	}
	if (m_state->bCaptured)
	{
		return true;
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

bool InputSystem::State::ReleaseRelativeMode()
{
	return !std::exchange(bCaptured, false) || SetSdlWindowRelativeMode(*BoundWindow, false);
}

bool InputSystem::IsMouseCaptured() const noexcept
{
	return m_state->bCaptured;
}
