#pragma once

#include "Device/RenderHardwareInterface.h"

#include <cstdint>
#include <memory>

class VulkanBackBufferPresentation;
class VulkanDescriptorService;
class VulkanGpuMemoryAllocator;
class VulkanRenderDeviceServices;
class VulkanResourceService;
class VulkanRhi;
class VulkanSamplerLibrary;
class VulkanSwapChain;

class VulkanRenderHardwareInterface final : public RenderHardwareInterface
{
public:
	VulkanRenderHardwareInterface(VulkanRhi& rhi, VulkanSwapChain& swapChain, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;
	~VulkanRenderHardwareInterface() noexcept override;

	VulkanRenderHardwareInterface(const VulkanRenderHardwareInterface&) = delete;
	VulkanRenderHardwareInterface& operator=(const VulkanRenderHardwareInterface&) = delete;
	VulkanRenderHardwareInterface(VulkanRenderHardwareInterface&&) = delete;
	VulkanRenderHardwareInterface& operator=(VulkanRenderHardwareInterface&&) = delete;

	std::uint32_t GetCurrentFrameIndex() const noexcept override;
	void WaitForIdle() noexcept;
	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept;
	void ResetTransientFrameResources() noexcept;
	void RebuildSwapChainBackBufferViews() noexcept;

private:
	friend class VulkanRenderDeviceServices;
	VulkanDescriptorService& GetVulkanDescriptors() noexcept;
	VulkanBackBufferPresentation& GetVulkanPresentation() noexcept;

	VulkanRhi* m_rhi = nullptr;
	std::unique_ptr<VulkanSamplerLibrary> m_samplerLibrary;
	std::uint32_t m_currentFrameIndex = 0;
};
