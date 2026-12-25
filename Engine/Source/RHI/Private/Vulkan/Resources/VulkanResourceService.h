#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <cstdint>
#include <string_view>

class VulkanGpuMemoryAllocator;
class VulkanDevice;

class VulkanResourceService final : public RhiResourceService
{
public:
	VulkanResourceService(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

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
	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
	const RhiCapabilities& m_capabilities;
};
