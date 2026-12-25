#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "Descriptors/RhiDescriptorSlots.h"
#include "RHI/Public/Device/RhiFrameConstants.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"

#include <array>
#include <cstdint>
#include <vector>

class D3D12DescriptorHeaps;
class D3D12Device;
struct RhiCapabilities;
struct ID3D12DescriptorHeap;

class D3D12DescriptorService final : public RhiDescriptorService
{
public:
	D3D12DescriptorService(D3D12Device& device, D3D12DescriptorHeaps& descriptorHeapManager, const RhiCapabilities& capabilities) noexcept;
	~D3D12DescriptorService() noexcept override;

	ID3D12DescriptorHeap* GetShaderResourceDescriptorHeap() const noexcept;
	void BeginFrame(std::uint32_t frameIndex) noexcept override;
	void BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept override;
	D3D12DescriptorHandle AllocateShaderVisibleDescriptor();
	void RetireShaderVisibleDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept;
	D3D12_GPU_DESCRIPTOR_HANDLE GetDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle) const noexcept;
	RhiResourceViewHandle CreateResourceView(const RhiResourceViewDesc& desc) override;
	void ReleaseResourceView(RhiResourceViewHandle view) noexcept override;
	RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept override;
	RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept override;

private:
	RhiDescriptorTableHandle CreateDescriptorTable(std::span<const RhiResourceViewHandle> views) override;
	void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept override;
	NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept override;

	struct DescriptorTableRecord
	{
		std::uint32_t DescriptorCount = 0;
		D3D12DescriptorHandle NativeHandle;
	};

	struct ResourceViewRecord
	{
		D3D12_DESCRIPTOR_HEAP_TYPE HeapType = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		D3D12DescriptorHandle NativeHandle;
		D3D12DescriptorHandle CopySource;

		D3D12_CPU_DESCRIPTOR_HANDLE GetCpuHandle() const noexcept { return CopySource.IsValid() ? CopySource.GetCPU() : NativeHandle.GetCPU(); }
	};

	static D3D12_DESCRIPTOR_HEAP_TYPE ResolveViewHeapType(RhiResourceViewKind kind) noexcept;
	bool WriteResourceViewDescriptor(const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE destination) noexcept;
	const DescriptorTableRecord* FindDescriptorTableRecord(RhiDescriptorTableHandle tableHandle) const noexcept;
	const ResourceViewRecord* FindResourceViewRecord(RhiResourceViewHandle view) const noexcept;
	void DestroyDescriptorTable(DescriptorTableRecord& record) noexcept;
	void DestroyResourceView(ResourceViewRecord& record) noexcept;
	void ReleaseAllDescriptors() noexcept;

	D3D12Device& m_device;
	D3D12DescriptorHeaps& m_descriptorHeaps;
	std::vector<DescriptorTableRecord> m_descriptorTableRecords;
	RhiDescriptorSlots m_descriptorTableSlots;
	std::vector<ResourceViewRecord> m_resourceViewRecords;
	RhiDescriptorSlots m_resourceViewSlots;
	std::array<std::vector<D3D12_CPU_DESCRIPTOR_HANDLE>, RhiFrameConstants::MaxFrameSlotCount> m_retiredShaderVisibleDescriptors;
	std::uint32_t m_currentFrameIndex = 0;
};
