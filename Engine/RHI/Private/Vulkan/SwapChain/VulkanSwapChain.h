#pragma once

#include "Device/RenderHardwareInterface.h"
#include "Frame/RhiFrameConstants.h"
#include "Presentation/RhiPresentationDefaults.h"
#include "Vulkan/VulkanIncludes.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <vector>

class VulkanRhi;
class Window;

class VulkanSwapChain final
{
public:
	VulkanSwapChain(VulkanRhi& rhi, Window& window, const RhiPresentationConfiguration& presentationConfiguration);
	~VulkanSwapChain() noexcept;

	VulkanSwapChain(const VulkanSwapChain&) = delete;
	VulkanSwapChain& operator=(const VulkanSwapChain&) = delete;
	VulkanSwapChain(VulkanSwapChain&&) = delete;
	VulkanSwapChain& operator=(VulkanSwapChain&&) = delete;

	bool AcquireNextImage(std::uint32_t frameIndex) noexcept;
	bool Present(VkSemaphore renderFinishedSemaphore) noexcept;
	void Resize() noexcept;
	bool ConsumeResizeRequest() noexcept;

	std::uint32_t GetCurrentBackBufferIndex() const noexcept { return m_currentBackBufferIndex; }

	RhiResourceHandle GetCurrentBackBufferResource() const noexcept;
	VkImage GetCurrentBackBufferImage() const noexcept;
	VkImageView GetCurrentBackBufferImageView() const noexcept;
	VkSemaphore GetImageAvailableSemaphore(std::uint32_t frameIndex) const noexcept;
	VkSemaphore GetCurrentRenderFinishedSemaphore() const noexcept;
	VkImage GetBackBufferImage(std::uint32_t index) const noexcept;
	VkImageView GetBackBufferImageView(std::uint32_t index) const noexcept;

	std::uint32_t GetBackBufferCount() const noexcept { return static_cast<std::uint32_t>(m_backBuffers.size()); }

	std::uint32_t GetMaximumFramesInFlight() const noexcept { return m_maximumFramesInFlight; }

	VkExtent3D GetBackBufferExtent() const noexcept { return VkExtent3D{m_extent.width, m_extent.height, 1u}; }

	RhiViewport GetDefaultViewport() const noexcept;
	RhiRect GetDefaultScissorRect() const noexcept;

	Window& GetHostWindow() noexcept { return *m_window; }

private:
	struct BackBufferRecord final
	{
		VkImage Image = VK_NULL_HANDLE;
		VkImageView ImageView = VK_NULL_HANDLE;
		VkSemaphore RenderFinishedSemaphore = VK_NULL_HANDLE;
	};

	void CreateSurface();
	void CreatePresentationSemaphores();
	void ReleasePresentationSemaphores() noexcept;
	bool TryCreateSwapChain();
	VkSurfaceCapabilitiesKHR QuerySurfaceCapabilities() const;
	VkSwapchainCreateInfoKHR BuildSwapChainCreateInfo(const VkSurfaceCapabilitiesKHR& capabilities, VkExtent2D extent, VkPresentModeKHR presentMode) const;
	void ReplaceNativeSwapChain(const VkSwapchainCreateInfoKHR& createInfo);
	void CreateBackBufferImageViews();
	void ReleaseBackBufferImageViews() noexcept;
	void ReleaseSwapChain() noexcept;
	bool HasValidWindowSize() const noexcept;
	void RequireSdrSurfaceFormat() const;
	VkPresentModeKHR SelectPresentMode(bool bVsyncEnabled) const;
	VkExtent2D SelectExtent(const VkSurfaceCapabilitiesKHR& capabilities) const noexcept;
	std::uint32_t SelectImageCount(const VkSurfaceCapabilitiesKHR& capabilities) const noexcept;
	VkImageView CreateImageView(VkImage image, VkFormat format) const;

	VulkanRhi& m_rhi;
	Window* m_window = nullptr;
	VkSurfaceKHR m_surface = VK_NULL_HANDLE;
	VkSwapchainKHR m_swapChain = VK_NULL_HANDLE;
	bool m_bVsyncEnabled = true;
	VkExtent2D m_extent = {};
	std::uint32_t m_configuredBackBufferCount = 0;
	std::uint32_t m_maximumFramesInFlight = 0;
	std::vector<BackBufferRecord> m_backBuffers;
	std::vector<VkSemaphore> m_imageAvailableSemaphores;
	std::uint32_t m_currentBackBufferIndex = 0;
	bool m_bResizeRequested = false;
};
