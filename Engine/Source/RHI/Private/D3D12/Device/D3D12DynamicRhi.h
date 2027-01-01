// Creates what one D3D12 device allocates from, its binding layouts and its pipelines.

#pragma once

#include "RHI/Public/Device/DynamicRhi.h"

class SwapChain;
class D3D12DescriptorHeaps;
class D3D12Device;
class D3D12GpuMemoryAllocator;

class D3D12DynamicRhi final : public DynamicRhi
{
public:
	D3D12DynamicRhi(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, D3D12DescriptorHeaps& descriptorHeaps, SwapChain& swapChain) noexcept;

	std::unique_ptr<RhiBindingLayout> CreateBindingLayout(const RhiBindingLayoutDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateComputePipeline(const RhiComputePipelineDesc& desc) override;
	std::unique_ptr<RhiRayTracingPipeline> CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) override;

private:
	D3D12Device& m_device;
};
