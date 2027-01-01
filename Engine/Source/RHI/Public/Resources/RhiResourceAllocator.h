// Creates buffers and textures, and releases them once the GPU has finished with them.

#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

class GpuMemoryAllocator;
struct GpuAllocationRecord;
struct RhiCapabilities;

class SPARKLE_RHI_API RhiResourceAllocator
{
public:
	virtual ~RhiResourceAllocator() noexcept;

	RhiResourceAllocator(const RhiResourceAllocator&) = delete;
	RhiResourceAllocator& operator=(const RhiResourceAllocator&) = delete;
	RhiResourceAllocator(RhiResourceAllocator&&) = delete;
	RhiResourceAllocator& operator=(RhiResourceAllocator&&) = delete;

	// Every create function returns an empty handle when the description is unusable or the allocation fails.
	RhiOwnedResourceHandle CreateTextureResource(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName);
	RhiOwnedResourceHandle CreateBufferResource(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName);
	RhiOwnedResourceHandle CreateHostUploadBuffer(const RhiBufferResourceDesc& desc, const void* data, std::wstring_view debugName);
	RhiOwnedResourceHandle CreateTlasInstanceBuffer(std::span<const RhiRayTracingInstanceDesc> instances, std::wstring_view debugName);

	bool WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept;

	// The native resource is destroyed once the GPU has finished every submission that used it.
	void ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept;
	RhiResourceHandle GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept;
	virtual RhiGpuVirtualAddress GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept = 0;

	virtual bool SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept = 0;

protected:
	RhiResourceAllocator(GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

private:
	friend class RhiDeviceResources;

	void DrainCompletedResourceReleases() noexcept;

	// The backend half of each public function: the description has been checked and the debug name is not empty.
	virtual std::unique_ptr<GpuAllocationRecord> CreateNativeTexture(
		const RhiTextureResourceDesc& desc,
		RhiResourceState initialState,
		RhiMemoryResidencyClass residencyClass,
		std::wstring_view debugName) = 0;
	virtual std::unique_ptr<GpuAllocationRecord> CreateNativeBuffer(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) = 0;

	GpuMemoryAllocator& m_memoryAllocator;
	const RhiCapabilities& m_capabilities;
};
