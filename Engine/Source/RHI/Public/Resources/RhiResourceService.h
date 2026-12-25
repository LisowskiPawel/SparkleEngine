#pragma once

#include "RHI/Public/Memory/RhiMemoryTypes.h"
#include "RHI/Public/RayTracing/RhiTlasDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <span>
#include <string_view>

class SPARKLE_RHI_API RhiResourceService
{
public:
	virtual ~RhiResourceService() noexcept = default;

	RhiResourceService(const RhiResourceService&) = delete;
	RhiResourceService& operator=(const RhiResourceService&) = delete;
	RhiResourceService(RhiResourceService&&) = delete;
	RhiResourceService& operator=(RhiResourceService&&) = delete;

	virtual RhiOwnedResourceHandle CreateTextureResource(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) = 0;

	virtual RhiOwnedResourceHandle CreateBufferResource(const RhiBufferResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName) = 0;

	RhiOwnedResourceHandle CreateHostUploadBuffer(const RhiBufferResourceDesc& desc, const void* data, std::wstring_view debugName);
	RhiOwnedResourceHandle CreateTlasInstanceBuffer(std::span<const RhiRayTracingInstanceDesc> instances, std::wstring_view debugName);

	virtual bool WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept = 0;
	virtual void ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept = 0;
	virtual RhiResourceHandle GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept = 0;
	virtual RhiGpuVirtualAddress GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept = 0;
	virtual RhiResourceAllocationInfo GetTextureAllocationInfo(const RhiTextureResourceDesc& desc) const noexcept = 0;
	virtual RhiResourceAllocationInfo GetBufferAllocationInfo(const RhiBufferResourceDesc& desc) const noexcept = 0;
	virtual RhiOwnedMemoryBlockHandle CreateTransientMemoryBlock(RhiTransientAllocationPool pool, std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName) = 0;
	virtual void ReleaseTransientMemoryBlock(RhiOwnedMemoryBlockHandle memoryBlock) noexcept = 0;

	virtual RhiOwnedResourceHandle CreateAliasingTextureResource(
		RhiOwnedMemoryBlockHandle memoryBlock,
		std::uint64_t memoryBlockOffset,
		const RhiTransientTextureAllocationDesc& desc,
		std::wstring_view debugName) = 0;

	virtual RhiOwnedResourceHandle CreateAliasingBufferResource(
		RhiOwnedMemoryBlockHandle memoryBlock,
		std::uint64_t memoryBlockOffset,
		const RhiTransientBufferAllocationDesc& desc,
		std::wstring_view debugName) = 0;

	virtual bool SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept = 0;

protected:
	RhiResourceService() noexcept = default;

private:
	friend class RhiDeviceResources;
	virtual void DrainCompletedResourceReleases() noexcept = 0;
};
