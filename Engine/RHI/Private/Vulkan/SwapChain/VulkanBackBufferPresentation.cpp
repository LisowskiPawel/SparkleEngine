#include "Vulkan/VulkanPCH.h"
#include "Vulkan/SwapChain/VulkanBackBufferPresentation.h"

#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/SwapChain/VulkanSwapChain.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Resources/VulkanResourceService.h"
#include "Vulkan/Commands/VulkanCommandRecordingContext.h"
#include "Vulkan/Commands/VulkanRenderCommandList.h"
#include "Vulkan/Commands/VulkanImageTransition.h"
#include "Vulkan/VulkanTypeConversions.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_backBufferPresentationLogger, "RHI.Vulkan.Interface");

VulkanBackBufferPresentation::VulkanBackBufferPresentation(VulkanSwapChain& swapChain, VulkanDescriptorService& descriptors, VulkanResourceService& resources, const std::uint32_t& frameIndex) noexcept
	:
	m_swapChain(&swapChain),
	m_descriptorService(&descriptors),
	m_resourceService(&resources),
	m_currentFrameIndex(frameIndex)
{
}

void VulkanBackBufferPresentation::SetCommandRecordingContext(VulkanCommandRecordingContext& context) noexcept
{
	m_commandRecordingContext = &context;
}

RenderCommandList& VulkanBackBufferPresentation::GetGraphicsCommandList() noexcept
{
	m_resourceService->DrainCompletedResourceReleases();
	return m_commandRecordingContext->GetCurrentCommandList(ERhiQueueType::Graphics, m_currentFrameIndex);
}

RhiViewport VulkanBackBufferPresentation::GetBackBufferViewport() const noexcept
{
	return m_swapChain->GetDefaultViewport();
}

RhiRect VulkanBackBufferPresentation::GetBackBufferScissorRect() const noexcept
{
	return m_swapChain->GetDefaultScissorRect();
}

RhiCpuDescriptorHandle VulkanBackBufferPresentation::GetBackBufferRenderTargetView() const noexcept
{
	return m_descriptorService->GetResourceViewCpuHandle(GetCurrentBackBufferViewHandle());
}

RhiResourceHandle VulkanBackBufferPresentation::GetBackBufferResource() const noexcept
{
	return m_swapChain->GetCurrentBackBufferResource();
}

RhiResourceViewHandle VulkanBackBufferPresentation::GetCurrentBackBufferViewHandle() const noexcept
{
	const std::uint32_t backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
	return m_descriptorService->GetSwapChainBackBufferView(backBufferIndex);
}

void VulkanBackBufferPresentation::RecordBeginPresentPass(RhiClearColorView clearColor) noexcept
{
	if (m_commandRecordingContext == nullptr)
	{
		Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan present rendering began before command recording was initialized.");
	}

	const VkImage backBuffer = m_swapChain->GetCurrentBackBufferImage();
	const RhiCpuDescriptorHandle backBufferView = GetBackBufferRenderTargetView();
	if (backBuffer == VK_NULL_HANDLE || !backBufferView)
	{
		Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan present rendering has no acquired swap-chain image and view.");
	}

	auto& commandList = static_cast<VulkanRenderCommandList&>(GetGraphicsCommandList());
	commandList.SetViewport(GetBackBufferViewport());
	commandList.SetScissorRect(GetBackBufferScissorRect());
	commandList.SetRenderTarget(backBufferView);

	const VkCommandBuffer commandBuffer = commandList.GetVulkanCommandBuffer();
	TransitionCurrentBackBuffer(commandBuffer, ResourceState::RenderTarget);
	commandList.BeginDynamicRenderingIfNeeded(clearColor);
}

void VulkanBackBufferPresentation::RecordEndPresentPass() noexcept
{
	if (m_commandRecordingContext == nullptr)
	{
		Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan present rendering ended before command recording was initialized.");
	}

	auto& commandList = static_cast<VulkanRenderCommandList&>(m_commandRecordingContext->GetCurrentCommandList(ERhiQueueType::Graphics, m_currentFrameIndex));
	commandList.EndRasterPass();
	TransitionCurrentBackBuffer(commandList.GetVulkanCommandBuffer(), ResourceState::Present);
}

void VulkanBackBufferPresentation::PrepareCurrentBackBufferForPresentation(VulkanRenderCommandList& commandList) noexcept
{
	const RhiResourceHandle backBuffer = m_swapChain->GetCurrentBackBufferResource();
	if (!commandList.TracksResource(backBuffer))
	{
		TransitionCurrentBackBuffer(commandList.GetVulkanCommandBuffer(), ResourceState::Present);
		return;
	}

	const std::uint32_t backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
	if (backBufferIndex < m_swapChainBackBufferLayouts.size())
	{
		m_swapChainBackBufferLayouts[backBufferIndex] = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		return;
	}
	Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan present preparation addressed an invalid swap-chain image index.");
}

void VulkanBackBufferPresentation::TransitionCurrentBackBuffer(VkCommandBuffer commandBuffer, ResourceState newState) noexcept
{
	if (commandBuffer == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan back-buffer transition has no command buffer.");
	}

	const std::uint32_t backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
	if (backBufferIndex >= m_swapChainBackBufferLayouts.size())
	{
		Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan back-buffer transition addressed an invalid swap-chain image index.");
	}

	const VulkanResourceStateMapping destinationState = VulkanTypeConversions::ToResourceStateMapping(newState);
	const VkImageLayout newLayout = destinationState.ImageLayout;
	VkImageLayout& currentLayout = m_swapChainBackBufferLayouts[backBufferIndex];
	if (currentLayout == newLayout)
	{
		return;
	}

	const ResourceState currentState = currentLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
		? ResourceState::Present
		: currentLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		? ResourceState::RenderTarget
		: ResourceState::Common;

	auto sourceState = currentLayout == VK_IMAGE_LAYOUT_UNDEFINED ? VulkanResourceStateMapping{} : VulkanTypeConversions::ToResourceStateMapping(currentState);
	sourceState.ImageLayout = currentLayout;
	const VkImageSubresourceRange range{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1};
	RecordVulkanImageTransition(commandBuffer, m_swapChain->GetCurrentBackBufferImage(), range, sourceState, destinationState);
	currentLayout = newLayout;
}

void VulkanBackBufferPresentation::RebuildSwapChainBackBufferViews() noexcept
{
	m_swapChainBackBufferLayouts.clear();
	const std::uint32_t backBufferCount = m_swapChain->GetBackBufferCount();
	m_swapChainBackBufferLayouts.assign(backBufferCount, VK_IMAGE_LAYOUT_UNDEFINED);
	m_descriptorService->RebuildSwapChainBackBufferViews(*m_swapChain);
}
