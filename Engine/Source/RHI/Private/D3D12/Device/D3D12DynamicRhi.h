#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>

class RhiRecordingResourceLifetime;
class D3D12DescriptorHeaps;
class D3D12GpuMemoryAllocator;
class D3D12CommandList;
class D3D12Device;
class D3D12SwapChain;

class D3D12DynamicRhi final : public DynamicRhi
{
public:
	D3D12DynamicRhi(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, D3D12DescriptorHeaps& descriptorHeapManager, D3D12SwapChain& swapChain) noexcept;
	~D3D12DynamicRhi() noexcept override;

	D3D12DynamicRhi(const D3D12DynamicRhi&) = delete;
	D3D12DynamicRhi& operator=(const D3D12DynamicRhi&) = delete;
	D3D12DynamicRhi(D3D12DynamicRhi&&) = delete;
	D3D12DynamicRhi& operator=(D3D12DynamicRhi&&) = delete;

	std::uint32_t GetCurrentFrameIndex() const noexcept override;
	std::unique_ptr<RhiBindingLayout> CreateBindingLayout(const RhiBindingLayoutDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc) override;
	std::unique_ptr<RhiPipeline> CreateComputePipeline(const RhiComputePipelineDesc& desc) override;
	std::unique_ptr<RhiRayTracingPipeline> CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) override;
	void WaitForIdle() noexcept;

private:
	friend class D3D12CommandList;

	D3D12_GPU_DESCRIPTOR_HANDLE ResolveDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle) const noexcept;
	RhiRecordingResourceLifetime* BeginResourceTracking(RhiResourceHandle resource, bool bCoordinatorRecording) noexcept;

	D3D12Device* m_device = nullptr;
};
