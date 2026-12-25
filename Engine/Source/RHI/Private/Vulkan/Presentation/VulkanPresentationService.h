#pragma once

#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "Vulkan/VulkanIncludes.h"

#include <vector>

class VulkanSwapChain;
class VulkanDescriptorService;
class VulkanCommandList;

class VulkanPresentationService final : public RhiPresentationService
{
public:
	VulkanPresentationService(VulkanSwapChain& swapChain, VulkanDescriptorService& descriptors) noexcept;
	void RebuildSwapChainBackBufferViews() noexcept;
	void PrepareCurrentBackBufferForPresentation(VulkanCommandList& commandList) noexcept;
	void TransitionCurrentBackBuffer(VkCommandBuffer commandBuffer, RhiResourceState newState) noexcept;

	RhiViewport GetBackBufferViewport() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept override;
	RhiResourceHandle GetBackBufferResource() const noexcept override;

private:
	RhiResourceViewHandle GetCurrentBackBufferViewHandle() const noexcept;
	void RecordBeginPresentPass(RhiCommandList& recording, RhiClearColorView clearColor) noexcept override;
	void RecordEndPresentPass(RhiCommandList& recording) noexcept override;

	VulkanSwapChain* m_swapChain;
	VulkanDescriptorService* m_descriptorService;
	std::vector<VkImageLayout> m_swapChainBackBufferLayouts;
};
