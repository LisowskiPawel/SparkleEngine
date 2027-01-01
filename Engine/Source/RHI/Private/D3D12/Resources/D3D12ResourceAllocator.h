// Creates the D3D12 side of the buffers and textures that clients describe.

#pragma once

#include "RHI/Public/Resources/RhiResourceAllocator.h"

class D3D12GpuMemoryAllocator;

class D3D12ResourceAllocator final : public RhiResourceAllocator
{
public:
	D3D12ResourceAllocator(D3D12GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

	RhiGpuVirtualAddress GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept override;
	bool SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept override;

private:
	std::unique_ptr<GpuAllocationRecord> CreateNativeTexture(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
		override;
	std::unique_ptr<GpuAllocationRecord> CreateNativeBuffer(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) override;

	D3D12GpuMemoryAllocator& m_memoryAllocator;
};
