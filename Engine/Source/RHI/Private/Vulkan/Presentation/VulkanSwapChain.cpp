#include "Vulkan/VulkanPCH.h"
#include "Platform/Public/Window/Win32WindowInterop.h"

#include "Vulkan/Presentation/VulkanSwapChain.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "RHI/Public/Device/RhiCVars.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Platform/Public/Window/Window.h"

#include <algorithm>
#include <format>
#include <limits>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanSwapChainLogger, "RHI.Vulkan.SwapChain");

static constexpr VkColorSpaceKHR SdrColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

VulkanSwapChain::VulkanSwapChain(VulkanDevice& device, Window& window, const RhiPresentationConfiguration& presentationConfiguration) :
	m_device(device),
	m_window(&window),
	m_configuredBackBufferCount(presentationConfiguration.BackBufferCount),
	m_maximumFramesInFlight(presentationConfiguration.MaximumFramesInFlight),
	m_imageAvailableSemaphores(m_maximumFramesInFlight, VK_NULL_HANDLE)
{
	CreateSurface();
	CreatePresentationSemaphores();
	if (!TryCreateSwapChain())
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "The initial Vulkan surface extent is zero.");
	}
}

VulkanSwapChain::~VulkanSwapChain() noexcept
{
	ReleaseSwapChain();
	ReleasePresentationSemaphores();
	if (m_surface != VK_NULL_HANDLE)
	{
		vkDestroySurfaceKHR(m_device.GetInstance(), m_surface, nullptr);
		m_surface = VK_NULL_HANDLE;
	}
}

bool VulkanSwapChain::AcquireNextImage(std::uint32_t frameIndex) noexcept
{
	if (m_swapChain == VK_NULL_HANDLE || !HasValidWindowSize())
	{
		return false;
	}

	const VkResult
		result = vkAcquireNextImageKHR(m_device.GetNativeDevice(), m_swapChain, std::numeric_limits<std::uint64_t>::max(), GetImageAvailableSemaphore(frameIndex), VK_NULL_HANDLE, &m_currentBackBufferIndex);

	if (result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		m_bResizeRequested = true;
		return false;
	}
	if (result == VK_SUBOPTIMAL_KHR || VulkanResult::Succeeded(result))
	{
		return true;
	}

	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::ObserveLoss(m_device, RhiQueueType::Graphics, result);
	#endif
	const auto failureMessage = VulkanResult::FormatFailure("vkAcquireNextImageKHR", result);
	Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, failureMessage);
	return false;
}

bool VulkanSwapChain::Present(VkSemaphore renderFinishedSemaphore) noexcept
{
	if (m_swapChain == VK_NULL_HANDLE)
	{
		return false;
	}

	const VkSemaphore waitSemaphores[] = {renderFinishedSemaphore};

	const VkPresentInfoKHR presentInfo{
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.pNext = nullptr,
		.waitSemaphoreCount = renderFinishedSemaphore != VK_NULL_HANDLE ? 1u : 0u,
		.pWaitSemaphores = renderFinishedSemaphore != VK_NULL_HANDLE ? waitSemaphores : nullptr,
		.swapchainCount = 1,
		.pSwapchains = &m_swapChain,
		.pImageIndices = &m_currentBackBufferIndex,
		.pResults = nullptr
	};

	const VkResult result = m_device.GetCommandQueue(RhiQueueType::Graphics).Present(presentInfo);
	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
	{
		m_bResizeRequested = true;
		return true;
	}
	VulkanResult::RequireSuccess(result, "vkQueuePresentKHR", g_vulkanSwapChainLogger);
	if (m_bVsyncEnabled != CVarVSync.Get())
	{
		m_bResizeRequested = true;
		return true;
	}
	return false;
}

void VulkanSwapChain::Resize() noexcept
{
	if (!HasValidWindowSize())
	{
		return;
	}

	(void) TryCreateSwapChain();
}

RhiResourceHandle VulkanSwapChain::GetCurrentBackBufferResource() const noexcept
{
	return RhiResourceHandle{GetCurrentBackBufferImage()};
}

VkImage VulkanSwapChain::GetCurrentBackBufferImage() const noexcept
{
	return GetBackBufferImage(m_currentBackBufferIndex);
}

bool VulkanSwapChain::ConsumeResizeRequest() noexcept
{
	return std::exchange(m_bResizeRequested, false);
}

VkSemaphore VulkanSwapChain::GetImageAvailableSemaphore(std::uint32_t frameIndex) const noexcept
{
	return m_imageAvailableSemaphores[frameIndex % m_imageAvailableSemaphores.size()];
}

VkSemaphore VulkanSwapChain::GetCurrentRenderFinishedSemaphore() const noexcept
{
	return m_currentBackBufferIndex < m_backBuffers.size() ? m_backBuffers[m_currentBackBufferIndex].RenderFinishedSemaphore : VK_NULL_HANDLE;
}

VkImage VulkanSwapChain::GetBackBufferImage(std::uint32_t index) const noexcept
{
	return index < m_backBuffers.size() ? m_backBuffers[index].Image : VK_NULL_HANDLE;
}

VkImageView VulkanSwapChain::GetBackBufferImageView(std::uint32_t index) const noexcept
{
	return index < m_backBuffers.size() ? m_backBuffers[index].ImageView : VK_NULL_HANDLE;
}

RhiViewport VulkanSwapChain::GetDefaultViewport() const noexcept
{
	return RhiViewport{.X = 0.0f, .Y = 0.0f, .Width = static_cast<float>(m_extent.width), .Height = static_cast<float>(m_extent.height), .MinDepth = 0.0f, .MaxDepth = 1.0f};
}

RhiRect VulkanSwapChain::GetDefaultScissorRect() const noexcept
{
	return RhiRect{.Left = 0, .Top = 0, .Right = static_cast<std::int32_t>(m_extent.width), .Bottom = static_cast<std::int32_t>(m_extent.height)};
}

void VulkanSwapChain::CreateSurface()
{
	const HWND hostWindow = m_window != nullptr ? static_cast<HWND>(GetWin32WindowHandle(*m_window)) : nullptr;
	const auto hostInstance = hostWindow != nullptr ? reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hostWindow, GWLP_HINSTANCE)) : nullptr;
	const VkWin32SurfaceCreateInfoKHR createInfo{.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, .pNext = nullptr, .flags = 0, .hinstance = hostInstance, .hwnd = hostWindow};

	const VkResult result = vkCreateWin32SurfaceKHR(m_device.GetInstance(), &createInfo, nullptr, &m_surface);
	VulkanResult::RequireSuccess(result, "vkCreateWin32SurfaceKHR", g_vulkanSwapChainLogger);

	VkBool32 supportsPresent = VK_FALSE;
	(void) vkGetPhysicalDeviceSurfaceSupportKHR(m_device.GetPhysicalDevice(), m_device.GetQueueFamilyIndex(RhiQueueType::Graphics), m_surface, &supportsPresent);
	if (supportsPresent != VK_TRUE)
	{
		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, "Selected Vulkan graphics queue family does not support the Win32 surface.");
	}
}

VkSurfaceCapabilitiesKHR VulkanSwapChain::QuerySurfaceCapabilities() const
{
	VkSurfaceCapabilitiesKHR capabilities{};
	const VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_device.GetPhysicalDevice(), m_surface, &capabilities);
	VulkanResult::RequireSuccess(result, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR", g_vulkanSwapChainLogger);
	return capabilities;
}

VkSwapchainCreateInfoKHR VulkanSwapChain::BuildSwapChainCreateInfo(const VkSurfaceCapabilitiesKHR& capabilities, VkExtent2D extent, VkPresentModeKHR presentMode) const
{
	const auto queueFamilies = m_device.GetResourceQueueFamilies();
	VkSwapchainCreateInfoKHR createInfo{
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.pNext = nullptr,
		.flags = 0,
		.surface = m_surface,
		.minImageCount = SelectImageCount(capabilities),
		.imageFormat = VulkanTypeConversions::ToVkFormat(RhiPresentationDefaults::SdrColorFormat),
		.imageColorSpace = SdrColorSpace,
		.imageExtent = extent,
		.imageArrayLayers = 1,
		.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
		.imageSharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE,
		.queueFamilyIndexCount = static_cast<std::uint32_t>(queueFamilies.size()),
		.pQueueFamilyIndices = queueFamilies.data(),
		.preTransform = capabilities.currentTransform,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = presentMode,
		.clipped = VK_TRUE,
		.oldSwapchain = m_swapChain
	};

	return createInfo;
}

void VulkanSwapChain::ReplaceNativeSwapChain(const VkSwapchainCreateInfoKHR& createInfo)
{
	ReleaseBackBufferImageViews();
	VkSwapchainKHR newSwapChain = VK_NULL_HANDLE;
	const VkResult result = vkCreateSwapchainKHR(m_device.GetNativeDevice(), &createInfo, nullptr, &newSwapChain);
	VulkanResult::RequireSuccess(result, "vkCreateSwapchainKHR", g_vulkanSwapChainLogger);

	if (createInfo.oldSwapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(m_device.GetNativeDevice(), createInfo.oldSwapchain, nullptr);
	}
	m_swapChain = newSwapChain;
}

bool VulkanSwapChain::TryCreateSwapChain()
{
	const auto capabilities = QuerySurfaceCapabilities();
	const VkExtent2D extent = SelectExtent(capabilities);
	if (extent.width == 0 || extent.height == 0)
	{
		// The Win32 surface can become minimized after the render thread reads the window size.
		return false;
	}

	RequireSdrSurfaceFormat();
	const bool bVsyncEnabled = CVarVSync.Get();
	const auto presentMode = SelectPresentMode(bVsyncEnabled);
	const auto createInfo = BuildSwapChainCreateInfo(capabilities, extent, presentMode);
	ReplaceNativeSwapChain(createInfo);
	m_extent = extent;
	m_bVsyncEnabled = bVsyncEnabled;
	CreateBackBufferImageViews();
	return true;
}

void VulkanSwapChain::CreateBackBufferImageViews()
{
	std::uint32_t imageCount = 0;
	VkResult result = vkGetSwapchainImagesKHR(m_device.GetNativeDevice(), m_swapChain, &imageCount, nullptr);
	VulkanResult::RequireSuccess(result, "vkGetSwapchainImagesKHR", g_vulkanSwapChainLogger);

	std::vector<VkImage> images(imageCount);
	result = vkGetSwapchainImagesKHR(m_device.GetNativeDevice(), m_swapChain, &imageCount, images.data());
	VulkanResult::RequireSuccess(result, "vkGetSwapchainImagesKHR", g_vulkanSwapChainLogger);

	m_backBuffers.clear();
	m_backBuffers.reserve(images.size());
	const VkFormat format = VulkanTypeConversions::ToVkFormat(RhiPresentationDefaults::SdrColorFormat);
	for (VkImage image : images)
	{
		BackBufferRecord record{.Image = image, .ImageView = CreateImageView(image, format)};
		const VkSemaphoreCreateInfo semaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, .pNext = nullptr, .flags = 0};
		const VkResult semaphoreResult = vkCreateSemaphore(m_device.GetNativeDevice(), &semaphoreInfo, nullptr, &record.RenderFinishedSemaphore);
		VulkanResult::RequireSuccess(semaphoreResult, "vkCreateSemaphore", g_vulkanSwapChainLogger);
		m_backBuffers.push_back(record);
	}
	m_currentBackBufferIndex = 0;
}

void VulkanSwapChain::CreatePresentationSemaphores()
{
	const VkSemaphoreCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, .pNext = nullptr, .flags = 0};
	for (VkSemaphore& semaphore : m_imageAvailableSemaphores)
	{
		const VkResult result = vkCreateSemaphore(m_device.GetNativeDevice(), &createInfo, nullptr, &semaphore);
		VulkanResult::RequireSuccess(result, "vkCreateSemaphore(imageAvailable)", g_vulkanSwapChainLogger);
	}
}

void VulkanSwapChain::ReleasePresentationSemaphores() noexcept
{
	for (VkSemaphore& semaphore : m_imageAvailableSemaphores)
	{
		if (semaphore != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(m_device.GetNativeDevice(), semaphore, nullptr);
			semaphore = VK_NULL_HANDLE;
		}
	}
}

void VulkanSwapChain::ReleaseBackBufferImageViews() noexcept
{
	for (BackBufferRecord& backBuffer : m_backBuffers)
	{
		if (backBuffer.ImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_device.GetNativeDevice(), backBuffer.ImageView, nullptr);
			backBuffer.ImageView = VK_NULL_HANDLE;
		}
		if (backBuffer.RenderFinishedSemaphore != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(m_device.GetNativeDevice(), backBuffer.RenderFinishedSemaphore, nullptr);
			backBuffer.RenderFinishedSemaphore = VK_NULL_HANDLE;
		}
		backBuffer.Image = VK_NULL_HANDLE;
	}
	m_backBuffers.clear();
}

void VulkanSwapChain::ReleaseSwapChain() noexcept
{
	ReleaseBackBufferImageViews();
	if (m_swapChain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(m_device.GetNativeDevice(), m_swapChain, nullptr);
		m_swapChain = VK_NULL_HANDLE;
	}
}

bool VulkanSwapChain::HasValidWindowSize() const noexcept
{
	return m_window != nullptr && m_window->HasValidSize();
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

	const VkFormat sdrFormat = VulkanTypeConversions::ToVkFormat(RhiPresentationDefaults::SdrColorFormat);
	const bool bSupportsSdr = std::ranges::any_of(formats, [sdrFormat](const VkSurfaceFormatKHR& format) noexcept { return format.format == sdrFormat && format.colorSpace == SdrColorSpace; });
	if (!bSupportsSdr)
	{
		const auto failureMessage = std::format("Requested Vulkan present format '{}' is not supported by the surface.", PixelFormatName(RhiPresentationDefaults::SdrColorFormat));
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

	VkExtent2D extent{.width = m_window != nullptr ? m_window->GetWidth() : 1u, .height = m_window != nullptr ? m_window->GetHeight() : 1u};
	extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
	extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
	return extent;
}

std::uint32_t VulkanSwapChain::SelectImageCount(const VkSurfaceCapabilitiesKHR& capabilities) const noexcept
{
	const std::uint32_t imageCount = m_configuredBackBufferCount;
	if (imageCount < capabilities.minImageCount || (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount))
	{
		const auto failureMessage = std::format(
			"Vulkan surface image-count range [{}, {}] does not include the configured count {}.",
			capabilities.minImageCount,
			capabilities.maxImageCount == 0 ? std::numeric_limits<std::uint32_t>::max() : capabilities.maxImageCount,
			imageCount);

		Diagnostics::Fatal(g_vulkanSwapChainLogger, __FILE__, __LINE__, failureMessage);
	}
	return imageCount;
}

VkImageView VulkanSwapChain::CreateImageView(VkImage image, VkFormat format) const
{
	const VkImageViewCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.image = image,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = format,
		.components = VkComponentMapping{.r = VK_COMPONENT_SWIZZLE_IDENTITY, .g = VK_COMPONENT_SWIZZLE_IDENTITY, .b = VK_COMPONENT_SWIZZLE_IDENTITY, .a = VK_COMPONENT_SWIZZLE_IDENTITY},
		.subresourceRange = VkImageSubresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1}
	};

	VkImageView imageView = VK_NULL_HANDLE;
	const VkResult result = vkCreateImageView(m_device.GetNativeDevice(), &createInfo, nullptr, &imageView);
	VulkanResult::RequireSuccess(result, "vkCreateImageView", g_vulkanSwapChainLogger);
	return imageView;
}
