// Creates what one Vulkan device allocates from, its binding layouts and its pipelines.

#pragma once

#include "RHI/Public/Device/DynamicRhi.h"

class SwapChain;
class VulkanDevice;
class VulkanGpuMemoryAllocator;

class VulkanDynamicRhi final : public DynamicRhi
{
public:
	VulkanDynamicRhi(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, SwapChain& swapChain) noexcept;

	std::unique_ptr<RhiBindingLayout> CreateBindingLayout(const RhiBindingLayoutDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateComputePipeline(const RhiComputePipelineDesc& desc) override;
	std::unique_ptr<RhiRayTracingPipeline> CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) override;

private:
	VulkanDevice& m_device;
};
