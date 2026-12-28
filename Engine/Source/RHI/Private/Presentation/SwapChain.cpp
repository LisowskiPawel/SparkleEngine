// The back buffers of one window and the order in which every backend acquires, presents and resizes them.

#include "Presentation/SwapChain.h"

#include "Commands/CommandQueue.h"
#include "Platform/Public/Window/Window.h"
#include "Presentation/RhiPresentationSettings.h"

SwapChain::SwapChain(Window& window, CommandQueue& graphicsQueue) noexcept :
	m_window(window),
	m_backBufferCount(CVarBackBufferCount.Get()),
	m_maximumFramesInFlight(CVarMaximumFramesInFlight.Get()),
	m_graphicsQueue(graphicsQueue)
{
}

SwapChain::~SwapChain() noexcept = default;

void SwapChain::Resize() noexcept
{
	if (m_window.HasValidSize())
	{
		// Presentation has no submission token, so the queue itself must run dry before its back buffers are released.
		m_graphicsQueue.WaitForIdle();
		ResizeNative();
	}
}
