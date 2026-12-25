#include "RHI/Public/Commands/RhiCommandList.h"
#include "D3D12/Presentation/D3D12PresentationService.h"

#include "D3D12/Presentation/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"

D3D12PresentationService::D3D12PresentationService(D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors) noexcept :
	RhiPresentationService(RhiBackendApi::D3D12),
	m_swapChain(&swapChain),
	m_descriptorService(&descriptors)
{
}

RhiViewport D3D12PresentationService::GetBackBufferViewport() const noexcept
{
	return m_swapChain->GetDefaultViewport();
}

RhiCpuDescriptorHandle D3D12PresentationService::GetBackBufferRenderTargetView() const noexcept
{
	return RhiCpuDescriptorHandle{m_swapChain->GetCPUHandle().ptr};
}

RhiResourceHandle D3D12PresentationService::GetBackBufferResource() const noexcept
{
	return RhiResourceHandle{m_swapChain->GetCurrentResource()};
}

void D3D12PresentationService::RecordBeginPresentPass(RhiCommandList& commandList, RhiClearColorView clearColor) noexcept
{
	commandList.TransitionResource(GetBackBufferResource(), RhiResourceState::Present, RhiResourceState::RenderTarget);
	m_descriptorService->BindGlobalDescriptorState(commandList);

	const RhiRasterColorAttachment color{.View = GetBackBufferRenderTargetView(), .Format = RhiPresentationDefaults::SdrColorFormat, .Clear = clearColor};
	commandList.BeginRasterPass(std::span(&color, 1));
}

void D3D12PresentationService::RecordEndPresentPass(RhiCommandList& commandList) noexcept
{
	commandList.TransitionResource(GetBackBufferResource(), RhiResourceState::RenderTarget, RhiResourceState::Present);
}
