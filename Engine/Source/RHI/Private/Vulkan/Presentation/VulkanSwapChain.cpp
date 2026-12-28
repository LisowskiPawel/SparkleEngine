// The Vulkan swap chain of one window, the views of its images and the semaphores that order it with rendering.

#include "Vulkan/Presentation/VulkanSwapChain.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Platform/Public/Window/Win32WindowInterop.h"
#include "Platform/Public/Window/Window.h"
#include "Presentation/RhiPresentationSettings.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>
#include <format>
#include <limits>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanSwapChainLogger, "RHI.Vulkan.SwapChain");

static constexpr VkColorSpaceKHR SdrColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
static constexpr VkImageUsageFlags BackBufferUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

VulkanSwapChain::VulkanSwapChain(VulkanDevice& device, Window& window, VulkanGpuMemoryAllocator& memoryAllocator) :
	SwapChain(window, device.GetCommandQueue(RhiQueueType::Graphics)),
	m_device(device),
	m_memoryAllocator(memoryAllocator),
	m_graphicsQueue(device.GetCommandQueue(RhiQueueType::Graphics))
{
	CreateSurface();
	RequireSdrSurfaceFormat();
	for (std::uint32_t frameIndex = 0; frameIndex < m_maximumFramesInFlight; ++frameIndex)
	{
		m_imageAvailableSemaphores.push_back(CreatePresentationSemaphore());
	}
	if (!TryCreate())
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "The initial Vulkan surface extent is zero.");
	}
	m_device.NotifyInterposerPresentationReady(true);
}

VulkanSwapChain::~VulkanSwapChain() noexcept
{
	ReleaseBackBuffers();
	vkDestroySwapchainKHR(m_device.GetNativeDevice(), m_swapChain, nullptr);
	for (const VkSemaphore semaphore : m_imageAvailableSemaphores)
	{
		vkDestroySemaphore(m_device.GetNativeDevice(), semaphore, nullptr);
	}
	vkDestroySurfaceKHR(m_device.GetInstance(), m_surface, nullptr);
}

bool VulkanSwapChain::AcquireBackBuffer(RhiCommandList& commandList, std::uint32_t frameIndex) noexcept
{
	if (!m_window.HasValidSize())
	{
		return false;
	}

	VkResult result = AcquireNextImage(frameIndex);
	if (result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		Resize();
		result = AcquireNextImage(frameIndex);
	}
	if (result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		return false;
	}

	m_graphicsQueue.WaitInNextSubmission(m_imageAvailableSemaphores[frameIndex]);
	const VkCommandBuffer commandBuffer = static_cast<VulkanCommandList&>(commandList).GetVulkanCommandBuffer();
	const VkImageSubresourceRange range{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1};
	const VulkanResourceStateMapping present = VulkanTypeConversions::ToResourceStateMapping(RhiResourceState::Present);
	// The submission waits for the image at every stage, so the barrier starts there to come after that wait.
	const VulkanResourceStateMapping acquired{.StageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .ImageLayout = VK_IMAGE_LAYOUT_UNDEFINED};
	RecordVulkanImageTransition(commandBuffer, m_backBuffers[m_currentBackBufferIndex].Image, range, acquired, present);
	return true;
}

VkResult VulkanSwapChain::AcquireNextImage(std::uint32_t frameIndex) noexcept
{
	const VkSemaphore imageAvailable = m_imageAvailableSemaphores[frameIndex];
	const VkResult result = vkAcquireNextImageKHR(m_device.GetNativeDevice(), m_swapChain, std::numeric_limits<std::uint64_t>::max(), imageAvailable, VK_NULL_HANDLE, &m_currentBackBufferIndex);
	if (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		return result;
	}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::ObserveLoss(m_device, RhiQueueType::Graphics, result);
#endif
	const auto failureMessage = VulkanResult::FormatFailure("vkAcquireNextImageKHR", result);
	Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, failureMessage);
}

void VulkanSwapChain::PreparePresent() noexcept
{
	m_graphicsQueue.SignalInNextSubmission(m_backBuffers[m_currentBackBufferIndex].RenderFinished);
}

void VulkanSwapChain::Present() noexcept
{
	const VkPresentInfoKHR presentInfo{
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &m_backBuffers[m_currentBackBufferIndex].RenderFinished,
		.swapchainCount = 1,
		.pSwapchains = &m_swapChain,
		.pImageIndices = &m_currentBackBufferIndex};
	const VkResult result = m_graphicsQueue.Present(presentInfo);
	const bool bStale = result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR;
	if (!bStale)
	{
		VulkanResult::RequireSuccess(result, "vkQueuePresentKHR", g_vulkanSwapChainLogger);
	}

	// The presentation mode is fixed when a swap chain is created, so a VSync change needs a new one.
	if (bStale || m_bVsyncEnabled != CVarVSync.Get())
	{
		Resize();
	}
}

void VulkanSwapChain::ResizeNative() noexcept
{
	// A window that lost its area keeps the old swap chain, which stays out of date until the area returns.
	TryCreate();
}

RhiResourceHandle VulkanSwapChain::GetBackBuffer() const noexcept
{
	return RhiResourceHandle{m_backBuffers[m_currentBackBufferIndex].Image};
}

RhiCpuDescriptorHandle VulkanSwapChain::GetBackBufferView() const noexcept
{
	return VulkanDescriptorHandles::MakeImageViewCpuHandle(m_backBuffers[m_currentBackBufferIndex].ImageView);
}

RhiViewport VulkanSwapChain::GetViewport() const noexcept
{
	return {.Width = static_cast<float>(m_extent.width), .Height = static_cast<float>(m_extent.height), .MaxDepth = 1.0f};
}

void VulkanSwapChain::CreateSurface()
{
	const auto windowHandle = static_cast<HWND>(GetWin32WindowHandle(m_window));
	const VkWin32SurfaceCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
		.hinstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(windowHandle, GWLP_HINSTANCE)),
		.hwnd = windowHandle};
	VulkanResult::RequireSuccess(vkCreateWin32SurfaceKHR(m_device.GetInstance(), &createInfo, nullptr, &m_surface), "vkCreateWin32SurfaceKHR", g_vulkanSwapChainLogger);

	VkBool32 bSupportsPresent = VK_FALSE;
	const std::uint32_t graphicsFamily = m_device.GetQueueFamilyIndex(RhiQueueType::Graphics);
	const VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(m_device.GetPhysicalDevice(), graphicsFamily, m_surface, &bSupportsPresent);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceSupportKHR", g_vulkanSwapChainLogger);
	if (bSupportsPresent != VK_TRUE)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "Selected Vulkan graphics queue family does not support the Win32 surface.");
	}
}

bool VulkanSwapChain::TryCreate()
{
	VkSurfaceCapabilitiesKHR capabilities{};
	const VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_device.GetPhysicalDevice(), m_surface, &capabilities);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR", g_vulkanSwapChainLogger);
	const VkExtent2D extent = SelectExtent(capabilities);
	if (extent.width == 0 || extent.height == 0)
	{
		// The Win32 surface can become minimized after the render thread reads the window size.
		return false;
	}

	RequireImageCount(capabilities);
	m_extent = extent;
	m_bVsyncEnabled = CVarVSync.Get();
	const auto queueFamilies = m_device.GetResourceQueueFamilies();
	const VkSwapchainCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.surface = m_surface,
		.minImageCount = m_backBufferCount,
		.imageFormat = VulkanTypeConversions::ToVkFormat(kRhiSdrColorFormat),
		.imageColorSpace = SdrColorSpace,
		.imageExtent = extent,
		.imageArrayLayers = 1,
		.imageUsage = BackBufferUsage,
		.imageSharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE,
		.queueFamilyIndexCount = static_cast<std::uint32_t>(queueFamilies.size()),
		.pQueueFamilyIndices = queueFamilies.data(),
		.preTransform = capabilities.currentTransform,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = SelectPresentMode(m_bVsyncEnabled),
		.clipped = VK_TRUE,
		.oldSwapchain = m_swapChain};
	ReplaceNativeSwapChain(createInfo);
	LoadBackBuffers();
	return true;
}

void VulkanSwapChain::ReplaceNativeSwapChain(const VkSwapchainCreateInfoKHR& createInfo)
{
	ReleaseBackBuffers();
	VkSwapchainKHR newSwapChain = VK_NULL_HANDLE;
	const VkResult result = vkCreateSwapchainKHR(m_device.GetNativeDevice(), &createInfo, nullptr, &newSwapChain);
	VulkanResult::RequireSuccess(result, "vkCreateSwapchainKHR", g_vulkanSwapChainLogger);

	if (createInfo.oldSwapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(m_device.GetNativeDevice(), createInfo.oldSwapchain, nullptr);
	}
	m_swapChain = newSwapChain;
}

void VulkanSwapChain::LoadBackBuffers()
{
	std::uint32_t imageCount = 0;
	VkResult result = vkGetSwapchainImagesKHR(m_device.GetNativeDevice(), m_swapChain, &imageCount, nullptr);
	VulkanResult::RequireSuccess(result, "vkGetSwapchainImagesKHR", g_vulkanSwapChainLogger);
	std::vector<VkImage> images(imageCount);
	result = vkGetSwapchainImagesKHR(m_device.GetNativeDevice(), m_swapChain, &imageCount, images.data());
	VulkanResult::RequireSuccess(result, "vkGetSwapchainImagesKHR", g_vulkanSwapChainLogger);

	for (const VkImage image : images)
	{
		const VulkanRecordingResource native{
			.Image = image,
			.Format = VulkanTypeConversions::ToVkFormat(kRhiSdrColorFormat),
			.Extent = {.width = m_extent.width, .height = m_extent.height, .depth = 1},
			.AspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.Usage = BackBufferUsage,
			.ResourceKind = VulkanGpuAllocationResourceKind::Image};
		m_backBuffers.push_back(
			{.Image = image, .ImageView = CreateImageView(image), .RenderFinished = CreatePresentationSemaphore(), .Record = m_memoryAllocator.RegisterExternalImage(native, L"RHI_BackBuffer")});
	}
	m_currentBackBufferIndex = 0;
}

void VulkanSwapChain::ReleaseBackBuffers() noexcept
{
	for (BackBuffer& backBuffer : m_backBuffers)
	{
		vkDestroyImageView(m_device.GetNativeDevice(), backBuffer.ImageView, nullptr);
		vkDestroySemaphore(m_device.GetNativeDevice(), backBuffer.RenderFinished, nullptr);
		m_memoryAllocator.QueueDestroyResource(std::move(backBuffer.Record));
	}
	m_backBuffers.clear();
}

VkSemaphore VulkanSwapChain::CreatePresentationSemaphore() const
{
	const VkSemaphoreCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
	VkSemaphore semaphore = VK_NULL_HANDLE;
	VulkanResult::RequireSuccess(vkCreateSemaphore(m_device.GetNativeDevice(), &createInfo, nullptr, &semaphore), "vkCreateSemaphore", g_vulkanSwapChainLogger);
	return semaphore;
}

void VulkanSwapChain::RequireSdrSurfaceFormat() const
{
	std::uint32_t formatCount = 0;
	VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(m_device.GetPhysicalDevice(), m_surface, &formatCount, nullptr);
	if (!VulkanResult::Succeeded(result) || formatCount == 0)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "No Vulkan surface formats are available.");
	}

	std::vector<VkSurfaceFormatKHR> formats(formatCount);
	result = vkGetPhysicalDeviceSurfaceFormatsKHR(m_device.GetPhysicalDevice(), m_surface, &formatCount, formats.data());
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceFormatsKHR", g_vulkanSwapChainLogger);

	const VkFormat sdrFormat = VulkanTypeConversions::ToVkFormat(kRhiSdrColorFormat);
	const bool bSupportsSdr = std::ranges::any_of(formats, [sdrFormat](const VkSurfaceFormatKHR& format) noexcept { return format.format == sdrFormat && format.colorSpace == SdrColorSpace; });
	if (!bSupportsSdr)
	{
		const auto failureMessage = std::format("Requested Vulkan present format '{}' is not supported by the surface.", PixelFormatName(kRhiSdrColorFormat));
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, failureMessage);
	}
}

VkPresentModeKHR VulkanSwapChain::SelectPresentMode(bool bVsyncEnabled) const
{
	if (bVsyncEnabled)
	{
		return VK_PRESENT_MODE_FIFO_KHR;
	}

	std::uint32_t presentModeCount = 0;
	VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(m_device.GetPhysicalDevice(), m_surface, &presentModeCount, nullptr);
	if (!VulkanResult::Succeeded(result) || presentModeCount == 0)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "VSync is disabled, but Vulkan present modes could not be queried.");
	}

	std::vector<VkPresentModeKHR> presentModes(presentModeCount);
	result = vkGetPhysicalDeviceSurfacePresentModesKHR(m_device.GetPhysicalDevice(), m_surface, &presentModeCount, presentModes.data());
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfacePresentModesKHR", g_vulkanSwapChainLogger);

	if (std::find(presentModes.begin(), presentModes.end(), VK_PRESENT_MODE_IMMEDIATE_KHR) != presentModes.end())
	{
		return VK_PRESENT_MODE_IMMEDIATE_KHR;
	}
	Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "VSync is disabled, but the Vulkan surface does not expose immediate presentation.");
}

VkExtent2D VulkanSwapChain::SelectExtent(const VkSurfaceCapabilitiesKHR& capabilities) const noexcept
{
	if (capabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max())
	{
		return capabilities.currentExtent;
	}

	const VkExtent2D minimum = capabilities.minImageExtent;
	const VkExtent2D maximum = capabilities.maxImageExtent;
	return {.width = std::clamp(m_window.GetWidth(), minimum.width, maximum.width), .height = std::clamp(m_window.GetHeight(), minimum.height, maximum.height)};
}

void VulkanSwapChain::RequireImageCount(const VkSurfaceCapabilitiesKHR& capabilities) const
{
	// A maximum of zero means that the surface has no limit.
	const std::uint32_t maximum = capabilities.maxImageCount != 0 ? capabilities.maxImageCount : std::numeric_limits<std::uint32_t>::max();
	if (m_backBufferCount < capabilities.minImageCount || m_backBufferCount > maximum)
	{
		const auto failureMessage = std::format("Vulkan surface image-count range [{}, {}] does not include the configured count {}.", capabilities.minImageCount, maximum, m_backBufferCount);
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, failureMessage);
	}
}

VkImageView VulkanSwapChain::CreateImageView(VkImage image) const
{
	const VkImageViewCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = image,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = VulkanTypeConversions::ToVkFormat(kRhiSdrColorFormat),
		.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1}};
	VkImageView imageView = VK_NULL_HANDLE;
	VulkanResult::RequireSuccess(vkCreateImageView(m_device.GetNativeDevice(), &createInfo, nullptr, &imageView), "vkCreateImageView", g_vulkanSwapChainLogger);
	return imageView;
}
