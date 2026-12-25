#pragma once

#include "RHI/Public/Device/DynamicRhi.h"

#include <cstdint>

class VulkanPresentationService;
class VulkanDescriptorService;
class VulkanGpuMemoryAllocator;
class VulkanDeviceResources;
class VulkanDevice;
class VulkanSwapChain;

class VulkanDynamicRhi final : public DynamicRhi
{
public:
	VulkanDynamicRhi(VulkanDevice& device, VulkanSwapChain& swapChain, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;
	~VulkanDynamicRhi() noexcept override;

	VulkanDynamicRhi(const VulkanDynamicRhi&) = delete;
	VulkanDynamicRhi& operator=(const VulkanDynamicRhi&) = delete;
	VulkanDynamicRhi(VulkanDynamicRhi&&) = delete;
	VulkanDynamicRhi& operator=(VulkanDynamicRhi&&) = delete;

	std::uint32_t GetCurrentFrameIndex() const noexcept override;
	std::unique_ptr<RhiBindingLayout> CreateBindingLayout(const RhiBindingLayoutDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateComputePipeline(const RhiComputePipelineDesc& desc) override;
	std::unique_ptr<RhiRayTracingPipeline> CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) override;
	void WaitForIdle() noexcept;
	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept;
	void RebuildSwapChainBackBufferViews() noexcept;

private:
	friend class VulkanDeviceResources;

	VulkanDescriptorService& GetVulkanDescriptors() noexcept;
	VulkanPresentationService& GetVulkanPresentation() noexcept;

	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
	std::uint32_t m_currentFrameIndex = 0;
};
