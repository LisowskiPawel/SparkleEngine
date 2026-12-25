#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <string_view>
#include <vector>

class D3D12GpuMemoryAllocator;
class D3D12Device;
struct D3D12GpuAllocationRecord;
struct D3D12GpuMemoryBlockRecord;

class D3D12ResourceService final : public RhiResourceService
{
public:
	D3D12ResourceService(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

	RhiOwnedResourceHandle CreateTextureResource(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) override;
	RhiOwnedResourceHandle CreateBufferResource(const RhiBufferResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) override;
	bool WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept override;
	void ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept override;
	RhiResourceHandle GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept override;
	RhiGpuVirtualAddress GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept override;
	RhiResourceAllocationInfo GetTextureAllocationInfo(const RhiTextureResourceDesc& desc) const noexcept override;
	RhiResourceAllocationInfo GetBufferAllocationInfo(const RhiBufferResourceDesc& desc) const noexcept override;
	RhiOwnedMemoryBlockHandle CreateTransientMemoryBlock(RhiTransientAllocationPool pool, std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName) override;
	void ReleaseTransientMemoryBlock(RhiOwnedMemoryBlockHandle memoryBlock) noexcept override;
	RhiOwnedResourceHandle CreateAliasingTextureResource(
		RhiOwnedMemoryBlockHandle memoryBlock,
		std::uint64_t memoryBlockOffset,
		const RhiTransientTextureAllocationDesc& desc,
		std::wstring_view debugName) override;
	RhiOwnedResourceHandle CreateAliasingBufferResource(
		RhiOwnedMemoryBlockHandle memoryBlock,
		std::uint64_t memoryBlockOffset,
		const RhiTransientBufferAllocationDesc& desc,
		std::wstring_view debugName) override;
	bool SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept override;
	void DrainCompletedResourceReleases() noexcept override;

private:
	RhiResourceAllocationInfo GetAllocationInfo(const D3D12_RESOURCE_DESC& desc) const noexcept;

	void CollectCrashDiagnosticsOnce() noexcept;

	D3D12Device& m_device;
	D3D12GpuMemoryAllocator& m_memoryAllocator;
	const RhiCapabilities& m_capabilities;
	// Aliased resources reference their memory block, so the blocks must be destroyed last.
	std::vector<std::unique_ptr<D3D12GpuMemoryBlockRecord>> m_pendingOwnedMemoryBlockReleases;
	std::vector<std::unique_ptr<D3D12GpuAllocationRecord>> m_pendingOwnedResourceReleases;
	bool m_bCrashDiagnosticsCollected = false;
};
