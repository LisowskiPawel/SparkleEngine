// The Vulkan swap chain of one window, the views of its images and the semaphores that order it with rendering.

#include "Vulkan/Presentation/VulkanSwapChain.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Platform/Public/Window/Win32WindowInterop.h"
#include "Platform/Public/Window/Window.h"
#include "Presentation/VSyncSettings.h"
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
		auto semaphore = CreatePresentationSemaphore();
		m_imageAvailableSemaphores.push_back(std::move(semaphore));
	}

	const bool bTryCreate = TryCreate();
	if (!bTryCreate)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "The initial Vulkan surface extent is zero.");
	}

	m_device.NotifyInterposerPresentationReady(true);
}

VulkanSwapChain::~VulkanSwapChain() noexcept
{
	ReleaseBackBuffers();
	const auto nativeDevice = m_device.GetNativeDevice();
	vkDestroySwapchainKHR(nativeDevice, m_swapChain, nullptr);

	for (const VkSemaphore semaphore : m_imageAvailableSemaphores)
	{
		const auto nativeDevice = m_device.GetNativeDevice();
		vkDestroySemaphore(nativeDevice, semaphore, nullptr);
	}

	const auto instance = m_device.GetInstance();
	vkDestroySurfaceKHR(instance, m_surface, nullptr);
}

bool VulkanSwapChain::AcquireBackBuffer(RhiCommandList& commandList, std::uint32_t frameIndex) noexcept
{
	const bool bHasValidSize = m_window.HasValidSize();
	if (!bHasValidSize)
	{
		return false;
	}

	VkResult result = AcquireNextImage(frameIndex);
	const bool bOutOfDate = result == VK_ERROR_OUT_OF_DATE_KHR;
	if (bOutOfDate)
	{
		Resize();
		result = AcquireNextImage(frameIndex);
	}

	const bool bIsOutOfDate = result == VK_ERROR_OUT_OF_DATE_KHR;
	if (bIsOutOfDate)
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
	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkAcquireNextImageKHR(nativeDevice, m_swapChain, std::numeric_limits<std::uint64_t>::max(), imageAvailable, VK_NULL_HANDLE, &m_currentBackBufferIndex);
	const bool bImageAcquired = result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR;
	const bool bRefreshSwapchain = bImageAcquired || result == VK_ERROR_OUT_OF_DATE_KHR;
	if (bRefreshSwapchain)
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
	const bool bRecreateSwapchain = bStale || m_bVSyncEnabled != CVarVSync.Get();
	if (bRecreateSwapchain)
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
	auto backBuffer = RhiResourceHandle{m_backBuffers[m_currentBackBufferIndex].Image};
	return backBuffer;
}

RhiCpuDescriptorHandle VulkanSwapChain::GetBackBufferView() const noexcept
{
	auto backBufferView = VulkanDescriptorHandles::MakeImageViewCpuHandle(m_backBuffers[m_currentBackBufferIndex].ImageView);
	return backBufferView;
}

RhiViewport VulkanSwapChain::GetViewport() const noexcept
{
	RhiViewport viewport = {.Width = static_cast<float>(m_extent.width), .Height = static_cast<float>(m_extent.height), .MaxDepth = 1.0f};
	return viewport;
}

void VulkanSwapChain::CreateSurface()
{
	const auto win32WindowHandle = GetWin32WindowHandle(m_window);
	const auto windowHandle = static_cast<HWND>(win32WindowHandle);
	const auto windowStyle = GetWindowLongPtrW(windowHandle, GWLP_HINSTANCE);
	const VkWin32SurfaceCreateInfoKHR createInfo{.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, .hinstance = reinterpret_cast<HINSTANCE>(windowStyle), .hwnd = windowHandle};
	const auto instance = m_device.GetInstance();
	const VkResult createWin32SurfaceKHRResult = vkCreateWin32SurfaceKHR(instance, &createInfo, nullptr, &m_surface);
	VulkanResult::RequireSuccess(createWin32SurfaceKHRResult, "vkCreateWin32SurfaceKHR", g_vulkanSwapChainLogger);

	VkBool32 bSupportsPresent = VK_FALSE;
	const std::uint32_t graphicsFamily = m_device.GetQueueFamilyIndex(RhiQueueType::Graphics);
	const auto physicalDevice = m_device.GetPhysicalDevice();
	const VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, graphicsFamily, m_surface, &bSupportsPresent);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceSupportKHR", g_vulkanSwapChainLogger);

	const bool bSupportsPresentDiffers = bSupportsPresent != VK_TRUE;
	if (bSupportsPresentDiffers)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "Selected Vulkan graphics queue family does not support the Win32 surface.");
	}
}

bool VulkanSwapChain::TryCreate()
{
	VkSurfaceCapabilitiesKHR capabilities{};
	const auto physicalDevice = m_device.GetPhysicalDevice();
	const VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, m_surface, &capabilities);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR", g_vulkanSwapChainLogger);

	const VkExtent2D extent = SelectExtent(capabilities);
	const bool bEmptyExtent = extent.width == 0 || extent.height == 0;
	if (bEmptyExtent)
	{
		// The Win32 surface can become minimized after the render thread reads the window size.
		return false;
	}

	RequireImageCount(capabilities);
	m_extent = extent;
	m_bVSyncEnabled = CVarVSync.Get();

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
		.presentMode = SelectPresentMode(m_bVSyncEnabled),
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
	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkCreateSwapchainKHR(nativeDevice, &createInfo, nullptr, &newSwapChain);
	VulkanResult::RequireSuccess(result, "vkCreateSwapchainKHR", g_vulkanSwapChainLogger);

	const bool bHasOldSwapchain = createInfo.oldSwapchain != VK_NULL_HANDLE;
	if (bHasOldSwapchain)
	{
		const auto nativeDevice = m_device.GetNativeDevice();
		vkDestroySwapchainKHR(nativeDevice, createInfo.oldSwapchain, nullptr);
	}

	m_swapChain = newSwapChain;
}

void VulkanSwapChain::LoadBackBuffers()
{
	std::uint32_t imageCount = 0;
	const auto nativeDevice = m_device.GetNativeDevice();
	VkResult result = vkGetSwapchainImagesKHR(nativeDevice, m_swapChain, &imageCount, nullptr);
	VulkanResult::RequireSuccess(result, "vkGetSwapchainImagesKHR", g_vulkanSwapChainLogger);

	std::vector<VkImage> images(imageCount);
	auto* const imagesData = images.data();
	result = vkGetSwapchainImagesKHR(nativeDevice, m_swapChain, &imageCount, imagesData);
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
		const auto nativeDevice = m_device.GetNativeDevice();
		vkDestroyImageView(nativeDevice, backBuffer.ImageView, nullptr);
		vkDestroySemaphore(nativeDevice, backBuffer.RenderFinished, nullptr);
		m_memoryAllocator.QueueDestroyResource(std::move(backBuffer.Record));
	}

	m_backBuffers.clear();
}

VkSemaphore VulkanSwapChain::CreatePresentationSemaphore() const
{
	const VkSemaphoreCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
	VkSemaphore semaphore = VK_NULL_HANDLE;
	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkCreateSemaphore(nativeDevice, &createInfo, nullptr, &semaphore);
	VulkanResult::RequireSuccess(result, "vkCreateSemaphore", g_vulkanSwapChainLogger);
	return semaphore;
}

void VulkanSwapChain::RequireSdrSurfaceFormat() const
{
	std::uint32_t formatCount = 0;
	const auto physicalDevice = m_device.GetPhysicalDevice();
	VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, m_surface, &formatCount, nullptr);
	const bool bMissingFormats = !VulkanResult::Succeeded(result) || formatCount == 0;
	if (bMissingFormats)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "No Vulkan surface formats are available.");
	}

	std::vector<VkSurfaceFormatKHR> formats(formatCount);
	auto* const formatsData = formats.data();
	result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, m_surface, &formatCount, formatsData);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceFormatsKHR", g_vulkanSwapChainLogger);

	const VkFormat sdrFormat = VulkanTypeConversions::ToVkFormat(kRhiSdrColorFormat);
	const bool bSupportsSdr = std::ranges::any_of(
		formats,
		[sdrFormat](const VkSurfaceFormatKHR& format) noexcept
		{
			const bool bMatches = format.format == sdrFormat && format.colorSpace == SdrColorSpace;
			return bMatches;
		});
	if (!bSupportsSdr)
	{
		const auto formatName = PixelFormatName(kRhiSdrColorFormat);
		const auto failureMessage = std::format("Requested Vulkan present format '{}' is not supported by the surface.", formatName);
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, failureMessage);
	}
}

VkPresentModeKHR VulkanSwapChain::SelectPresentMode(bool bVSyncEnabled) const
{
	if (bVSyncEnabled)
	{
		return VK_PRESENT_MODE_FIFO_KHR;
	}

	std::uint32_t presentModeCount = 0;
	const auto physicalDevice = m_device.GetPhysicalDevice();
	VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, m_surface, &presentModeCount, nullptr);
	const bool bMissingPresentModes = !VulkanResult::Succeeded(result) || presentModeCount == 0;
	if (bMissingPresentModes)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "VSync is disabled, but Vulkan present modes could not be queried.");
	}

	std::vector<VkPresentModeKHR> presentModes(presentModeCount);
	auto* const presentModesData = presentModes.data();
	result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, m_surface, &presentModeCount, presentModesData);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfacePresentModesKHR", g_vulkanSwapChainLogger);

	const bool bFoundFind = std::find(presentModes.begin(), presentModes.end(), VK_PRESENT_MODE_IMMEDIATE_KHR) != presentModes.end();
	if (bFoundFind)
	{
		return VK_PRESENT_MODE_IMMEDIATE_KHR;
	}

	Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "VSync is disabled, but the Vulkan surface does not expose immediate presentation.");
}

VkExtent2D VulkanSwapChain::SelectExtent(const VkSurfaceCapabilitiesKHR& capabilities) const noexcept
{
	const bool bWidthDiffers = capabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max();
	if (bWidthDiffers)
	{
		return capabilities.currentExtent;
	}

	const VkExtent2D minimum = capabilities.minImageExtent;
	const VkExtent2D maximum = capabilities.maxImageExtent;
	const auto windowWidth = m_window.GetWidth();
	const auto windowHeight = m_window.GetHeight();
	VkExtent2D extent = {.width = std::clamp(windowWidth, minimum.width, maximum.width), .height = std::clamp(windowHeight, minimum.height, maximum.height)};
	return extent;
}

void VulkanSwapChain::RequireImageCount(const VkSurfaceCapabilitiesKHR& capabilities) const
{
	// A maximum of zero means that the surface has no limit.
	const std::uint32_t maximum = capabilities.maxImageCount != 0 ? capabilities.maxImageCount : std::numeric_limits<std::uint32_t>::max();
	const bool bInvalidBufferCount = m_backBufferCount < capabilities.minImageCount || m_backBufferCount > maximum;
	if (bInvalidBufferCount)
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
	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkCreateImageView(nativeDevice, &createInfo, nullptr, &imageView);
	VulkanResult::RequireSuccess(result, "vkCreateImageView", g_vulkanSwapChainLogger);
	return imageView;
}
