// The current back buffer of the swap chain: where clients draw, and the pass that draws there.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

class RhiCommandList;
class RhiDescriptorAllocator;
class SwapChain;

// Every back buffer stores sRGB-encoded SDR values in UNorm channels.
inline constexpr PixelFormat kRhiSdrColorFormat = PixelFormat::R8G8B8A8_UNorm;

class SPARKLE_RHI_API RhiBackBuffer final
{
public:
	RhiBackBuffer(SwapChain& swapChain, const RhiDescriptorAllocator& descriptorAllocator) noexcept;

	RhiBackBuffer(const RhiBackBuffer&) = delete;
	RhiBackBuffer& operator=(const RhiBackBuffer&) = delete;
	RhiBackBuffer(RhiBackBuffer&&) = delete;
	RhiBackBuffer& operator=(RhiBackBuffer&&) = delete;

	RhiViewport GetViewport() const noexcept;
	RhiCpuDescriptorHandle GetRenderTargetView() const noexcept;
	RhiResourceHandle GetResource() const noexcept;
	void BeginPresentRenderPass(RhiCommandList& commandList, RhiClearColorView clearColor) noexcept;
	void EndPresentRenderPass() noexcept;

private:
	SwapChain& m_swapChain;
	const RhiDescriptorAllocator& m_descriptorAllocator;
	RhiCommandList* m_recordingList = nullptr;
};
