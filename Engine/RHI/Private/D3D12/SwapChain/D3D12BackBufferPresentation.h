#pragma once

#include "Presentation/RhiPresentationService.h"

class RenderCommandList;
class D3D12Rhi;
class D3D12SwapChain;
class D3D12DescriptorService;
class D3D12ResourceService;
class D3D12CommandRecordingContext;
class D3D12RenderCommandList;

class D3D12BackBufferPresentation final : public RhiPresentationService
{
public:
	D3D12BackBufferPresentation(D3D12Rhi& rhi, D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors, D3D12ResourceService& resources) noexcept;
	void SetCommandRecordingContext(D3D12CommandRecordingContext& context) noexcept;

	RhiViewport GetBackBufferViewport() const noexcept override;
	RhiRect GetBackBufferScissorRect() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept override;
	RhiResourceHandle GetBackBufferResource() const noexcept override;

private:
	void RecordBeginPresentPass(RhiClearColorView clearColor) noexcept override;
	void RecordEndPresentPass() noexcept override;
	RenderCommandList& GetGraphicsCommandList() noexcept;

	D3D12Rhi* m_rhi;
	D3D12SwapChain* m_swapChain;
	D3D12DescriptorService* m_descriptorService;
	D3D12ResourceService* m_resourceService;
	D3D12CommandRecordingContext* m_commandRecordingContext = nullptr;
};
