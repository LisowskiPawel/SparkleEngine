#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"
#include "Device/RenderHardwareInterface.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <memory>

class RhiRecordingResourceLifetime;
class D3D12DescriptorHeapManager;
class D3D12GpuMemoryAllocator;
class D3D12RenderCommandList;
class D3D12Rhi;
class D3D12SwapChain;

class D3D12RenderHardwareInterface final : public RenderHardwareInterface
{
public:
	D3D12RenderHardwareInterface(
		D3D12Rhi& rhi,
		D3D12GpuMemoryAllocator& memoryAllocator,
		D3D12DescriptorHeapManager& descriptorHeapManager,
		D3D12SwapChain& swapChain) noexcept;
	~D3D12RenderHardwareInterface() noexcept override;

	D3D12RenderHardwareInterface(const D3D12RenderHardwareInterface&) = delete;
	D3D12RenderHardwareInterface& operator=(const D3D12RenderHardwareInterface&) = delete;
	D3D12RenderHardwareInterface(D3D12RenderHardwareInterface&&) = delete;
	D3D12RenderHardwareInterface& operator=(D3D12RenderHardwareInterface&&) = delete;

	std::uint32_t GetCurrentFrameIndex() const noexcept override;
	void WaitForIdle() noexcept;
	void SetSamplerTableHandle(RhiDescriptorTableHandle samplerTableHandle) noexcept;

private:
	friend class D3D12RenderCommandList;

	D3D12_GPU_DESCRIPTOR_HANDLE ResolveDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex = 0) const noexcept;
	RhiRecordingResourceLifetime* BeginResourceTracking(RhiResourceHandle resource, bool bCoordinatorRecording) noexcept;

	D3D12Rhi* m_rhi = nullptr;
};
