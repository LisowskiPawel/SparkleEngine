#include "RHI/Public/Commands/RenderCommandList.h"
#include "D3D12/Presentation/D3D12BackBufferPresentation.h"

#include "D3D12/Presentation/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"

D3D12BackBufferPresentation::D3D12BackBufferPresentation(D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors) noexcept :
	RhiPresentationService(ERhiBackendApi::D3D12),
	m_swapChain(&swapChain),
	m_descriptorService(&descriptors)
{
}

RhiViewport D3D12BackBufferPresentation::GetBackBufferViewport() const noexcept
{
	return m_swapChain->GetDefaultViewport();
}

RhiRect D3D12BackBufferPresentation::GetBackBufferScissorRect() const noexcept
{
	return m_swapChain->GetDefaultScissorRect();
}

RhiCpuDescriptorHandle D3D12BackBufferPresentation::GetBackBufferRenderTargetView() const noexcept
{
	return RhiCpuDescriptorHandle{m_swapChain->GetCPUHandle().ptr};
}

RhiResourceHandle D3D12BackBufferPresentation::GetBackBufferResource() const noexcept
{
	return RhiResourceHandle{m_swapChain->GetCurrentResource()};
}

void D3D12BackBufferPresentation::RecordBeginPresentPass(RenderCommandList& commandList, RhiClearColorView clearColor) noexcept
{
	commandList.TransitionResource(GetBackBufferResource(), ResourceState::Present, ResourceState::RenderTarget);
	m_descriptorService->BindGlobalDescriptorState(commandList);

	const RhiRasterColorAttachment color{.View = GetBackBufferRenderTargetView(), .Format = RhiPresentationDefaults::SdrColorFormat, .Clear = clearColor};
	commandList.BeginRasterPass(std::span(&color, 1));
}

void D3D12BackBufferPresentation::RecordEndPresentPass(RenderCommandList& commandList) noexcept
{
	commandList.TransitionResource(GetBackBufferResource(), ResourceState::RenderTarget, ResourceState::Present);
}
