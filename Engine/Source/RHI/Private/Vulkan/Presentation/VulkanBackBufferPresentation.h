#pragma once

#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Interop/ResourceState.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "Vulkan/VulkanIncludes.h"

#include <vector>

class VulkanSwapChain;
class VulkanDescriptorService;
class VulkanRenderCommandList;

class VulkanBackBufferPresentation final : public RhiPresentationService
{
public:
	VulkanBackBufferPresentation(VulkanSwapChain& swapChain, VulkanDescriptorService& descriptors) noexcept;
	void RebuildSwapChainBackBufferViews() noexcept;
	void PrepareCurrentBackBufferForPresentation(VulkanRenderCommandList& commandList) noexcept;
	void TransitionCurrentBackBuffer(VkCommandBuffer commandBuffer, ResourceState newState) noexcept;

	RhiViewport GetBackBufferViewport() const noexcept override;
	RhiRect GetBackBufferScissorRect() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept override;
	RhiResourceHandle GetBackBufferResource() const noexcept override;

private:
	RhiResourceViewHandle GetCurrentBackBufferViewHandle() const noexcept;
	void RecordBeginPresentPass(RenderCommandList& recording, RhiClearColorView clearColor) noexcept override;
	void RecordEndPresentPass(RenderCommandList& recording) noexcept override;

	VulkanSwapChain* m_swapChain;
	VulkanDescriptorService* m_descriptorService;
	std::vector<VkImageLayout> m_swapChainBackBufferLayouts;
};
