// Lets clients draw into the current back buffer of the swap chain.

#include "RHI/Public/Presentation/RhiPresentationService.h"

#include "Presentation/SwapChain.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_presentationLogger, "RHI.Presentation");

RhiPresentationService::RhiPresentationService(SwapChain& swapChain, const RhiDescriptorService& descriptorService) noexcept :
	m_swapChain(swapChain),
	m_descriptorService(descriptorService)
{
}

RhiViewport RhiPresentationService::GetBackBufferViewport() const noexcept
{
	auto backBufferViewport = m_swapChain.GetViewport();
	return backBufferViewport;
}

RhiCpuDescriptorHandle RhiPresentationService::GetBackBufferRenderTargetView() const noexcept
{
	auto backBufferRenderTargetView = m_swapChain.GetBackBufferView();
	return backBufferRenderTargetView;
}

RhiResourceHandle RhiPresentationService::GetBackBufferResource() const noexcept
{
	auto backBufferResource = m_swapChain.GetBackBuffer();
	return backBufferResource;
}

void RhiPresentationService::BeginPresentRenderPass(RhiCommandList& commandList, RhiClearColorView clearColor) noexcept
{
	const bool bHasRecordingList = m_recordingList != nullptr;
	if (bHasRecordingList)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering began while another present render pass was active.");
	}

	const bool bNotGraphics = commandList.GetQueueType() != RhiQueueType::Graphics;
	if (bNotGraphics)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering requires a graphics command list.");
	}

	m_recordingList = &commandList;

	// The pass draws to the whole back buffer. Both are set before the pass begins because Vulkan takes its render area from the scissor.
	const RhiViewport viewport = GetBackBufferViewport();
	const RhiRect scissorRect{.Left = 0, .Top = 0, .Right = static_cast<std::int32_t>(viewport.Width), .Bottom = static_cast<std::int32_t>(viewport.Height)};
	commandList.SetViewport(viewport);
	commandList.SetScissorRect(scissorRect);

	const RhiResourceHandle backBuffer = GetBackBufferResource();
	commandList.TransitionResource(backBuffer, RhiResourceState::Present, RhiResourceState::RenderTarget);
	m_descriptorService.BindGlobalDescriptorState(commandList);

	const RhiRasterColorAttachment color{.View = GetBackBufferRenderTargetView(), .Format = kRhiSdrColorFormat, .Clear = clearColor};
	commandList.BeginRasterPass(std::span(&color, 1));
}

void RhiPresentationService::EndPresentRenderPass() noexcept
{
	const bool bMissingRecordingList = m_recordingList == nullptr;
	if (bMissingRecordingList)
	{
		Diagnostics::Fatal(g_presentationLogger, __FILE__, __LINE__, "Present rendering ended without a matching begin.");
	}

	const RhiResourceHandle backBuffer = GetBackBufferResource();
	m_recordingList->EndRasterPass();
	m_recordingList->TransitionResource(backBuffer, RhiResourceState::RenderTarget, RhiResourceState::Present);
	m_recordingList = nullptr;
}
