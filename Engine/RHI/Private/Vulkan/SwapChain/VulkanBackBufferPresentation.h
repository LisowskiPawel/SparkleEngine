#pragma once

#include "Presentation/RhiPresentationService.h"
#include "Interop/ResourceState.h"
#include "Resources/RhiResourceView.h"
#include "Vulkan/VulkanIncludes.h"

#include <vector>

class RenderCommandList;
class VulkanRhi;
class VulkanSwapChain;
class VulkanDescriptorService;
class VulkanResourceService;
class VulkanCommandRecordingContext;
class VulkanRenderCommandList;

class VulkanBackBufferPresentation final : public RhiPresentationService
{
public:
	VulkanBackBufferPresentation(VulkanSwapChain& swapChain, VulkanDescriptorService& descriptors, VulkanResourceService& resources, const std::uint32_t& frameIndex) noexcept;
	void SetCommandRecordingContext(VulkanCommandRecordingContext& context) noexcept;
	void RebuildSwapChainBackBufferViews() noexcept;
	void PrepareCurrentBackBufferForPresentation(VulkanRenderCommandList& commandList) noexcept;
	void TransitionCurrentBackBuffer(VkCommandBuffer commandBuffer, ResourceState newState) noexcept;

	RhiViewport GetBackBufferViewport() const noexcept override;
	RhiRect GetBackBufferScissorRect() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept override;
	RhiResourceHandle GetBackBufferResource() const noexcept override;

private:
	RhiResourceViewHandle GetCurrentBackBufferViewHandle() const noexcept;
	VulkanRenderCommandList& PrepareBackBufferRendering() noexcept;
	void RecordBeginPresentPass(RhiClearColorView clearColor) noexcept override;
	void RecordEndPresentPass() noexcept override;
	RenderCommandList& GetGraphicsCommandList() noexcept;

	VulkanSwapChain* m_swapChain;
	VulkanDescriptorService* m_descriptorService;
	VulkanResourceService* m_resourceService;
	VulkanCommandRecordingContext* m_commandRecordingContext = nullptr;
	const std::uint32_t& m_currentFrameIndex;
	std::vector<VkImageLayout> m_swapChainBackBufferLayouts;
};
