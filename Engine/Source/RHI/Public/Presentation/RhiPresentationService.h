// Lets clients draw into the current back buffer of the swap chain.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

class RhiCommandList;
class RhiDescriptorService;
class SwapChain;

// Every back buffer stores sRGB-encoded SDR values in UNorm channels.
inline constexpr PixelFormat kRhiSdrColorFormat = PixelFormat::R8G8B8A8_UNorm;

class SPARKLE_RHI_API RhiPresentationService final
{
public:
	RhiPresentationService(SwapChain& swapChain, const RhiDescriptorService& descriptorService) noexcept;

	RhiPresentationService(const RhiPresentationService&) = delete;
	RhiPresentationService& operator=(const RhiPresentationService&) = delete;
	RhiPresentationService(RhiPresentationService&&) = delete;
	RhiPresentationService& operator=(RhiPresentationService&&) = delete;

	RhiViewport GetBackBufferViewport() const noexcept;
	RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept;
	RhiResourceHandle GetBackBufferResource() const noexcept;
	void BeginPresentRenderPass(RhiCommandList& commandList, RhiClearColorView clearColor) noexcept;
	void EndPresentRenderPass() noexcept;

private:
	SwapChain& m_swapChain;
	const RhiDescriptorService& m_descriptorService;
	RhiCommandList* m_recordingList = nullptr;
};
