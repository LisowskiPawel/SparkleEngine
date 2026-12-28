// The back buffers of one window and the order in which every backend acquires, presents and resizes them.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>

class CommandQueue;
class RhiCommandList;
class Window;

class SwapChain
{
public:
	virtual ~SwapChain() noexcept;

	SwapChain(const SwapChain&) = delete;
	SwapChain& operator=(const SwapChain&) = delete;
	SwapChain(SwapChain&&) = delete;
	SwapChain& operator=(SwapChain&&) = delete;

	std::uint32_t GetBackBufferCount() const noexcept { return m_backBufferCount; }

	std::uint32_t GetMaximumFramesInFlight() const noexcept { return m_maximumFramesInFlight; }

	// Blocks until presentation has room for another frame, where the native API can say so before a back buffer is acquired.
	virtual void WaitForPresentationSlot() noexcept {}

	// Makes the next back buffer current, in the present state and with undefined contents. False while the window has no area.
	virtual bool AcquireBackBuffer(RhiCommandList& commandList, std::uint32_t frameIndex) noexcept = 0;

	// Comes before the submission that presentation has to wait for.
	virtual void PreparePresent() noexcept {}

	virtual void Present() noexcept = 0;

	// Matches the back buffers to the window; does nothing while the window has no area.
	void Resize() noexcept;

	virtual RhiResourceHandle GetBackBuffer() const noexcept = 0;
	virtual RhiCpuDescriptorHandle GetBackBufferView() const noexcept = 0;
	virtual RhiViewport GetViewport() const noexcept = 0;

protected:
	SwapChain(Window& window, CommandQueue& graphicsQueue) noexcept;

	Window& m_window;
	const std::uint32_t m_backBufferCount;
	const std::uint32_t m_maximumFramesInFlight;

private:
	// The GPU has finished with the current back buffers.
	virtual void ResizeNative() noexcept = 0;

	CommandQueue& m_graphicsQueue;
};
