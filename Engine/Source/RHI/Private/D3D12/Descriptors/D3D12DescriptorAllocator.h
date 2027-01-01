// Places resource views and descriptor tables in the D3D12 descriptor heaps.

#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"

#include <array>
#include <cstdint>
#include <vector>

class D3D12DescriptorHeaps;
class D3D12Device;

class D3D12DescriptorAllocator final : public RhiDescriptorAllocator
{
public:
	D3D12DescriptorAllocator(D3D12Device& device, D3D12DescriptorHeaps& descriptorHeaps, const RhiCapabilities& capabilities) noexcept;
	~D3D12DescriptorAllocator() noexcept override;

	void BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept override;
	RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept override;
	RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept override;
	D3D12_GPU_DESCRIPTOR_HANDLE GetDescriptorTableGpuHandle(RhiDescriptorTableHandle table) const noexcept;

	// Single shader-visible descriptors for a library that writes its own.
	ID3D12DescriptorHeap* GetShaderResourceDescriptorHeap() const noexcept;
	D3D12DescriptorHandle AllocateShaderVisibleDescriptor();
	void RetireShaderVisibleDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept;

private:
	struct DescriptorTableRecord final
	{
		std::uint32_t DescriptorCount = 0;
		D3D12DescriptorHandle NativeHandle;
	};

	struct ResourceViewRecord final
	{
		D3D12_DESCRIPTOR_HEAP_TYPE HeapType = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		D3D12DescriptorHandle NativeHandle;

		// D3D12 cannot copy from a shader-visible heap, so tables are filled from this one.
		D3D12DescriptorHandle CopySource;

		D3D12_CPU_DESCRIPTOR_HANDLE GetCpuHandle() const noexcept
		{
			const auto cpuHandle = CopySource.IsValid() ? CopySource.GetCPU() : NativeHandle.GetCPU();
			return cpuHandle;
		}
	};

	void BeginFrame(std::uint32_t frameIndex) noexcept override;

	bool CreateNativeView(std::uint32_t slot, const RhiResourceViewDesc& desc) override;
	void DestroyNativeView(std::uint32_t slot) noexcept override;
	bool CreateNativeTable(std::uint32_t slot, std::span<const std::uint32_t> viewSlots) override;
	void DestroyNativeTable(std::uint32_t slot) noexcept override;
	NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept override;

	void FreeRetiredShaderVisibleDescriptors(std::uint32_t frameIndex) noexcept;

	D3D12Device& m_device;
	D3D12DescriptorHeaps& m_descriptorHeaps;
	std::vector<DescriptorTableRecord> m_descriptorTables;
	std::vector<ResourceViewRecord> m_resourceViews;
	std::array<std::vector<D3D12_CPU_DESCRIPTOR_HANDLE>, kRhiMaxFrameSlotCount> m_retiredShaderVisibleDescriptors;
	std::uint32_t m_currentFrameIndex = 0;
};
