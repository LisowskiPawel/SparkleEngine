#include "Vulkan/VulkanPCH.h"
#include "Vulkan/Presentation/VulkanPresentationService.h"

#include "Vulkan/Presentation/VulkanSwapChain.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/VulkanTypeConversions.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_backBufferPresentationLogger, "RHI.Vulkan.Interface");

VulkanPresentationService::VulkanPresentationService(VulkanSwapChain& swapChain, VulkanDescriptorService& descriptors) noexcept :
	RhiPresentationService(RhiBackendApi::Vulkan),
	m_swapChain(&swapChain),
	m_descriptorService(&descriptors)
{
}

RhiViewport VulkanPresentationService::GetBackBufferViewport() const noexcept
{
	return m_swapChain->GetDefaultViewport();
}

RhiCpuDescriptorHandle VulkanPresentationService::GetBackBufferRenderTargetView() const noexcept
{
	return m_descriptorService->GetResourceViewCpuHandle(GetCurrentBackBufferViewHandle());
}

RhiResourceHandle VulkanPresentationService::GetBackBufferResource() const noexcept
{
	return m_swapChain->GetCurrentBackBufferResource();
}

RhiResourceViewHandle VulkanPresentationService::GetCurrentBackBufferViewHandle() const noexcept
{
	const std::uint32_t backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
	return m_descriptorService->GetSwapChainBackBufferView(backBufferIndex);
}

void VulkanPresentationService::RecordBeginPresentPass(RhiCommandList& recording, RhiClearColorView clearColor) noexcept
{
	const VkImage backBuffer = m_swapChain->GetCurrentBackBufferImage();
	const RhiCpuDescriptorHandle backBufferView = GetBackBufferRenderTargetView();
	if (backBuffer == VK_NULL_HANDLE || !backBufferView)
	{
		Diagnostics::Fatal(g_backBufferPresentationLogger, __FILE__, __LINE__, "Vulkan present rendering has no acquired swap-chain image and view.");
	}

	auto& commandList = static_cast<VulkanCommandList&>(recording);
	commandList.SetViewport(GetBackBufferViewport());
	const RhiRect backBufferScissorRect = m_swapChain->GetDefaultScissorRect();
	commandList.SetScissorRect(backBufferScissorRect);

	const VkCommandBuffer commandBuffer = commandList.GetVulkanCommandBuffer();
	TransitionCurrentBackBuffer(commandBuffer, RhiResourceState::RenderTarget);
	const RhiRasterColorAttachment color{.View = backBufferView, .Format = RhiPresentationDefaults::SdrColorFormat, .Clear = clearColor};
	commandList.BeginRasterPass(std::span(&color, 1));
}

void VulkanPresentationService::RecordEndPresentPass(RhiCommandList& recording) noexcept
{
	auto& commandList = static_cast<VulkanCommandList&>(recording);
	commandList.EndRasterPass();
	TransitionCurrentBackBuffer(commandList.GetVulkanCommandBuffer(), RhiResourceState::Present);
}

void VulkanPresentationService::PrepareCurrentBackBufferForPresentation(VulkanCommandList& commandList) noexcept
{
	const RhiResourceHandle backBuffer = m_swapChain->GetCurrentBackBufferResource();
	if (!commandList.TracksResource(backBuffer))
	{
		TransitionCurrentBackBuffer(commandList.GetVulkanCommandBuffer(), RhiResourceState::Present);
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

void VulkanPresentationService::TransitionCurrentBackBuffer(VkCommandBuffer commandBuffer, RhiResourceState newState) noexcept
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

	const RhiResourceState currentState = currentLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
		? RhiResourceState::Present
		: currentLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		? RhiResourceState::RenderTarget
		: RhiResourceState::Common;

	auto sourceState = currentLayout == VK_IMAGE_LAYOUT_UNDEFINED ? VulkanResourceStateMapping{} : VulkanTypeConversions::ToResourceStateMapping(currentState);
	sourceState.ImageLayout = currentLayout;
	const VkImageSubresourceRange range{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1};
	RecordVulkanImageTransition(commandBuffer, m_swapChain->GetCurrentBackBufferImage(), range, sourceState, destinationState);
	currentLayout = newLayout;
}

void VulkanPresentationService::RebuildSwapChainBackBufferViews() noexcept
{
	m_swapChainBackBufferLayouts.clear();
	const std::uint32_t backBufferCount = m_swapChain->GetBackBufferCount();
	m_swapChainBackBufferLayouts.assign(backBufferCount, VK_IMAGE_LAYOUT_UNDEFINED);
	m_descriptorService->RebuildSwapChainBackBufferViews(*m_swapChain);
}
