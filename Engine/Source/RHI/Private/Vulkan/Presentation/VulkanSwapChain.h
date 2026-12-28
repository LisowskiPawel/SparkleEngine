// The Vulkan swap chain of one window, the views of its images and the semaphores that order it with rendering.

#pragma once

#include "Presentation/SwapChain.h"
#include "Vulkan/VulkanIncludes.h"

#include <memory>
#include <vector>

class VulkanCommandQueue;
class VulkanDevice;
class VulkanGpuMemoryAllocator;
struct GpuAllocationRecord;

class VulkanSwapChain final : public SwapChain
{
public:
	VulkanSwapChain(VulkanDevice& device, Window& window, VulkanGpuMemoryAllocator& memoryAllocator);
	~VulkanSwapChain() noexcept override;

	bool AcquireBackBuffer(RhiCommandList& commandList, std::uint32_t frameIndex) noexcept override;
	void PreparePresent() noexcept override;
	void Present() noexcept override;

	RhiResourceHandle GetBackBuffer() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferView() const noexcept override;
	RhiViewport GetViewport() const noexcept override;

private:
	struct BackBuffer final
	{
		VkImage Image = VK_NULL_HANDLE;
		VkImageView ImageView = VK_NULL_HANDLE;
		VkSemaphore RenderFinished = VK_NULL_HANDLE;

		// Lets command lists use the image like any other resource.
		std::unique_ptr<GpuAllocationRecord> Record;
	};

	void ResizeNative() noexcept override;
	void CreateSurface();
	void RequireSdrSurfaceFormat() const;

	// False when the surface has no area.
	bool TryCreate();
	void ReplaceNativeSwapChain(const VkSwapchainCreateInfoKHR& createInfo);
	void LoadBackBuffers(const VkSwapchainCreateInfoKHR& swapChain);
	void ReleaseBackBuffers() noexcept;

	// Out of date means that the swap chain has to be replaced before it yields another image.
	VkResult AcquireNextImage(std::uint32_t frameIndex) noexcept;
	VkSemaphore CreatePresentationSemaphore() const;
	VkImageView CreateImageView(VkImage image, VkFormat format) const;

	VkPresentModeKHR SelectPresentMode(bool bVSyncEnabled) const;
	VkExtent2D SelectExtent(const VkSurfaceCapabilitiesKHR& capabilities) const noexcept;
	void RequireImageCount(const VkSurfaceCapabilitiesKHR& capabilities) const;

	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
	VulkanCommandQueue& m_graphicsQueue;
	VkSurfaceKHR m_surface = VK_NULL_HANDLE;
	VkSwapchainKHR m_swapChain = VK_NULL_HANDLE;
	bool m_bVSyncEnabled = true;
	VkExtent2D m_extent = {};
	std::vector<BackBuffer> m_backBuffers;

	// One for each frame in flight: an acquire signals it before the image that it returns is known.
	std::vector<VkSemaphore> m_imageAvailableSemaphores;
	std::uint32_t m_currentBackBufferIndex = 0;
};
