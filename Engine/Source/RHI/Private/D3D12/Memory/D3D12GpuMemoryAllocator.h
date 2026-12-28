// Allocates D3D12 buffers and textures through D3D12MA in the state each heap requires.

#pragma once

#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <D3D12MemAlloc.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <cstdint>
#include <memory>
#include <string_view>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12GpuMemoryAllocator final : public GpuMemoryAllocator
{
public:
	explicit D3D12GpuMemoryAllocator(D3D12Device& device) noexcept;
	~D3D12GpuMemoryAllocator() noexcept override;

	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept override;
	std::unique_ptr<D3D12GpuAllocationRecord> CreateBuffer(const D3D12_RESOURCE_DESC& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) noexcept;
	std::unique_ptr<D3D12GpuAllocationRecord> CreateAccelerationStructure(std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept;
	std::unique_ptr<D3D12GpuAllocationRecord> CreateTexture(
		const D3D12_RESOURCE_DESC& desc,
		D3D12_RESOURCE_STATES initialState,
		const D3D12_CLEAR_VALUE* optimizedClearValue,
		RhiMemoryResidencyClass residencyClass,
		std::wstring_view debugName) noexcept;

	std::unique_ptr<GpuAllocationRecord> CreateHostBuffer(GpuHostBufferKind kind, std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept override;
	RhiGpuVirtualAddress GetBufferAddress(const GpuAllocationRecord& buffer) const noexcept override;

private:
	bool FlushMappedRange(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes) noexcept override;
	bool InvalidateMappedRange(const GpuAllocationRecord& buffer) noexcept override;

	std::unique_ptr<D3D12GpuAllocationRecord> CreateResource(
		std::unique_ptr<D3D12GpuAllocationRecord> record,
		const D3D12_RESOURCE_DESC& desc,
		const D3D12MA::ALLOCATION_DESC& allocationDesc,
		D3D12_RESOURCE_STATES initialState,
		const D3D12_CLEAR_VALUE* optimizedClearValue,
		std::wstring_view debugName) noexcept;
	void RegisterResource(D3D12GpuAllocationRecord& record, std::wstring_view debugName) noexcept;

	D3D12Device& m_device;
	ComPtr<D3D12MA::Allocator> m_allocator;
};
