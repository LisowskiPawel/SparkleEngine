// Allocates Vulkan buffers and images through VMA with the usage each kind requires.

#pragma once

#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <cstdint>
#include <memory>
#include <string_view>

class VulkanDevice;
struct VmaAllocator_T;

struct VulkanMemoryRequest final
{
	RhiMemoryResidencyClass ResidencyClass = RhiMemoryResidencyClass::DeviceLocal;
	VkDeviceSize MinimumAlignment = 1;

	// A command slot owns its upload pages on the recording thread. Every other resource belongs to the coordinator.
	bool bRecordingSlotOwned = false;
};

class VulkanGpuMemoryAllocator final : public GpuMemoryAllocator
{
public:
	explicit VulkanGpuMemoryAllocator(VulkanDevice& device) noexcept;
	~VulkanGpuMemoryAllocator() noexcept override;

	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept override;

	std::unique_ptr<VulkanGpuAllocationRecord> CreateBuffer(VkBufferCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept;
	std::unique_ptr<VulkanGpuAllocationRecord> CreateImage(VkImageCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept;

	// The record of an image that a swap chain owns.
	std::unique_ptr<GpuAllocationRecord> RegisterExternalImage(const VulkanRecordingResource& native, std::wstring_view debugName) noexcept;

	std::unique_ptr<GpuAllocationRecord> CreateHostBuffer(GpuHostBufferKind kind, std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept override;
	RhiGpuVirtualAddress GetBufferAddress(const GpuAllocationRecord& buffer) const noexcept override;

	VulkanGpuAllocationRecord* FindAllocationRecord(RhiResourceHandle resource) const noexcept;

	// Workers see only the recording snapshot. The coordinator can also use resources created after it.
	bool ResolveRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording, VulkanRecordingResource& outResource) const noexcept;

private:
	friend struct VulkanGpuAllocationRecord;

	bool FlushMappedRange(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes) noexcept override;
	bool InvalidateMappedRange(const GpuAllocationRecord& buffer) noexcept override;

	void DestroyResource(VulkanGpuAllocationRecord& record) noexcept;
	std::unique_ptr<VulkanGpuAllocationRecord> RegisterResource(const VulkanRecordingResource& native, VmaAllocation_T* allocation, bool bRecordingSlotOwned, std::wstring_view debugName) noexcept;

	VulkanDevice& m_device;
	VmaAllocator_T* m_allocator = nullptr;
};
