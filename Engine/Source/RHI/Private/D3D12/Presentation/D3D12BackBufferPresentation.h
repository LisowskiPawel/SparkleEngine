#pragma once

#include "RHI/Public/Presentation/RhiPresentationService.h"

class D3D12SwapChain;
class D3D12DescriptorService;

class D3D12BackBufferPresentation final : public RhiPresentationService
{
public:
	D3D12BackBufferPresentation(D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors) noexcept;

	RhiViewport GetBackBufferViewport() const noexcept override;
	RhiRect GetBackBufferScissorRect() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept override;
	RhiResourceHandle GetBackBufferResource() const noexcept override;

private:
	void RecordBeginPresentPass(RenderCommandList& commandList, RhiClearColorView clearColor) noexcept override;
	void RecordEndPresentPass(RenderCommandList& commandList) noexcept override;

	D3D12SwapChain* m_swapChain;
	D3D12DescriptorService* m_descriptorService;
};
