#include "Commands/RenderCommandList.h"
#include "D3D12/SwapChain/D3D12BackBufferPresentation.h"

#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/SwapChain/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"
#include "D3D12/Resources/D3D12ResourceService.h"
#include "D3D12/Commands/D3D12CommandRecordingContext.h"

D3D12BackBufferPresentation::D3D12BackBufferPresentation(D3D12Rhi& rhi, D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors, D3D12ResourceService& resources) noexcept :
	m_rhi(&rhi),
	m_swapChain(&swapChain),
	m_descriptorService(&descriptors),
	m_resourceService(&resources)
{
}

void D3D12BackBufferPresentation::SetCommandRecordingContext(D3D12CommandRecordingContext& context) noexcept
{
	m_commandRecordingContext = &context;
}

RenderCommandList& D3D12BackBufferPresentation::GetGraphicsCommandList() noexcept
{
	m_resourceService->DrainCompletedResourceReleases();
	return m_commandRecordingContext->GetCurrentCommandList(ERhiQueueType::Graphics, m_rhi->GetCurrentFrameIndex());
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

void D3D12BackBufferPresentation::RecordBeginPresentPass(RhiClearColorView clearColor) noexcept
{
	RenderCommandList& commandList = GetGraphicsCommandList();
	commandList.TransitionResource(GetBackBufferResource(), ResourceState::Present, ResourceState::RenderTarget);
	m_descriptorService->BindGlobalDescriptorState(commandList);

	const RhiCpuDescriptorHandle renderTargetView = GetBackBufferRenderTargetView();
	commandList.SetRenderTarget(renderTargetView);
	commandList.ClearRenderTarget(renderTargetView, clearColor);
}

void D3D12BackBufferPresentation::RecordEndPresentPass() noexcept
{
	RenderCommandList& commandList = GetGraphicsCommandList();
	commandList.TransitionResource(GetBackBufferResource(), ResourceState::RenderTarget, ResourceState::Present);
}
