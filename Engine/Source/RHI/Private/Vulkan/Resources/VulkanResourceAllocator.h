// Creates the Vulkan side of the buffers and images that clients describe.

#pragma once

#include "RHI/Public/Resources/RhiResourceAllocator.h"

class VulkanGpuMemoryAllocator;

class VulkanResourceAllocator final : public RhiResourceAllocator
{
public:
	VulkanResourceAllocator(VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

	RhiGpuVirtualAddress GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept override;
	bool SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept override;

private:
	std::unique_ptr<GpuAllocationRecord> CreateNativeTexture(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
		override;
	std::unique_ptr<GpuAllocationRecord> CreateNativeBuffer(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) override;

	VulkanGpuMemoryAllocator& m_memoryAllocator;
};
