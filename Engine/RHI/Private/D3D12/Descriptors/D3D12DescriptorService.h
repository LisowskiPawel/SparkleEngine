#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"
#include "Descriptors/RhiDescriptorService.h"
#include "Descriptors/RhiDescriptorSlots.h"
#include "Frame/RhiFrameConstants.h"
#include "Interop/RhiNativeHandles.h"
#include "RHI/Public/Interop/ResourceState.h"

#include <memory>
#include <array>
#include <cstdint>
#include <vector>

class D3D12DescriptorHeapManager;
class D3D12InteropService;
class D3D12Rhi;
struct RhiCapabilities;
struct ID3D12DescriptorHeap;

class D3D12DescriptorService final : public RhiDescriptorService
{
public:
	D3D12DescriptorService(D3D12Rhi& rhi, D3D12DescriptorHeapManager& descriptorHeapManager, const RhiCapabilities& capabilities) noexcept;
	~D3D12DescriptorService() noexcept override;

	ID3D12DescriptorHeap* GetShaderResourceDescriptorHeap() const noexcept;
	void BeginFrame(std::uint32_t frameIndex) noexcept override;
	std::unique_ptr<RenderBindingSet> CreateBindingSet(const RenderBindingSetDesc& desc) override;
	void BindGlobalDescriptorState(RenderCommandList& commandList) const noexcept override;
	RhiDescriptorAllocation AllocateDescriptor(ERhiDescriptorAllocatorType descriptorType);
	void ReleaseDescriptor(ERhiDescriptorAllocatorType descriptorType, const RhiDescriptorAllocation& allocation) noexcept;
	RhiDescriptorTableHandle AllocateDescriptorTable(ERhiDescriptorAllocatorType descriptorType, std::uint32_t descriptorCount) override;
	RhiCpuDescriptorHandle GetDescriptorTableCpuHandle(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex = 0) const noexcept;
	RhiGpuDescriptorHandle GetDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex = 0) const noexcept;
	void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept override;
	RhiDescriptorTableBinding GetSharedSamplerBinding(const RhiSamplerDesc& samplerDesc) const noexcept override;
	void SetSamplerTableHandle(RhiDescriptorTableHandle samplerTableHandle) noexcept;
	RhiResourceViewHandle CreateResourceView(const RhiResourceViewDesc& desc) override;
	bool WriteResourceView(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex, RhiResourceViewHandle view) noexcept override;
	void ReleaseResourceView(RhiResourceViewHandle view) noexcept override;
	RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept override;
	RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept override;

private:
	void ReclaimDescriptorAllocations(std::uint32_t frameIndex) noexcept;
	void ReclaimDescriptorTables(std::uint32_t frameIndex) noexcept;
	void ReclaimResourceViews(std::uint32_t frameIndex) noexcept;

	friend class D3D12InteropService;

	NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, ResourceState state) const noexcept;

	struct DescriptorTableRecord
	{
		ERhiDescriptorAllocatorType descriptorType = ERhiDescriptorAllocatorType::ShaderResource;
		std::uint32_t descriptorCount = 0;
		D3D12DescriptorHandle nativeHandle;
	};

	struct ResourceViewRecord
	{
		ERhiDescriptorAllocatorType descriptorType = ERhiDescriptorAllocatorType::ShaderResource;
		RhiDescriptorAllocation descriptorAllocation = {};
		D3D12DescriptorHandle copySourceHandle = {};

		bool IsAllocated() const noexcept { return descriptorAllocation.IsValid(); }
	};

	struct RetiredDescriptorAllocation
	{
		ERhiDescriptorAllocatorType descriptorType = ERhiDescriptorAllocatorType::ShaderResource;
		RhiDescriptorAllocation allocation = {};
	};

	static ERhiDescriptorAllocatorType ResolveResourceViewDescriptorAllocatorType(ERhiResourceViewKind kind) noexcept;
	bool WriteResourceViewDescriptor(const RhiResourceViewDesc& desc, RhiCpuDescriptorHandle destination) noexcept;
	const DescriptorTableRecord* FindDescriptorTableRecord(RhiDescriptorTableHandle tableHandle) const noexcept;
	const ResourceViewRecord* FindResourceViewRecord(RhiResourceViewHandle view) const noexcept;
	void DestroyDescriptorAllocation(ERhiDescriptorAllocatorType descriptorType, const RhiDescriptorAllocation& allocation) noexcept;
	void DestroyDescriptorTable(DescriptorTableRecord& record) noexcept;
	void DestroyResourceView(ResourceViewRecord& record) noexcept;
	void ReleaseAllDescriptors() noexcept;

	D3D12Rhi* m_rhi = nullptr;
	D3D12DescriptorHeapManager* m_descriptorHeapManager = nullptr;
	const RhiCapabilities* m_capabilities = nullptr;
	RhiDescriptorTableHandle m_samplerTableHandle = {};
	std::vector<DescriptorTableRecord> m_descriptorTableRecords;
	RhiDescriptorSlots m_descriptorTableSlots;
	std::vector<ResourceViewRecord> m_resourceViewRecords;
	RhiDescriptorSlots m_resourceViewSlots;
	std::array<std::vector<RetiredDescriptorAllocation>, RhiFrameConstants::MaxFrameSlotCount> m_retiredDescriptorAllocations;
	std::array<std::vector<std::uint32_t>, RhiFrameConstants::MaxFrameSlotCount> m_retiredDescriptorTables;
	std::array<std::vector<std::uint32_t>, RhiFrameConstants::MaxFrameSlotCount> m_retiredResourceViews;
	std::uint32_t m_currentFrameIndex = 0;
};
