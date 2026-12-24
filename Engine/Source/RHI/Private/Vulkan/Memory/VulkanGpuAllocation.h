#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "Memory/RhiRecordingResourceLifetime.h"
#include "Vulkan/Memory/VulkanRecordingResource.h"

#include <cstdint>
#include <string>

struct VmaAllocation_T;
struct VmaAllocator_T;
class VulkanGpuMemoryAllocator;

struct VulkanGpuMemoryBlockRecord final
{
	VmaAllocator_T* Allocator = nullptr;
	VmaAllocation_T* Allocation = nullptr;
	VkDeviceSize SizeInBytes = 0;
	VkDeviceSize Alignment = 0;
	std::string DebugName;
	std::uint32_t AliasingResourceCount = 0;
	RhiRecordingResourceLifetime RecordingLifetime;

	VulkanGpuMemoryBlockRecord() noexcept = default;
	~VulkanGpuMemoryBlockRecord() noexcept;

	VulkanGpuMemoryBlockRecord(const VulkanGpuMemoryBlockRecord&) = delete;
	VulkanGpuMemoryBlockRecord& operator=(const VulkanGpuMemoryBlockRecord&) = delete;
	VulkanGpuMemoryBlockRecord(VulkanGpuMemoryBlockRecord&&) = delete;
	VulkanGpuMemoryBlockRecord& operator=(VulkanGpuMemoryBlockRecord&&) = delete;
};

struct VulkanGpuAllocationRecord final
{
	VulkanRecordingResource Native;
	VmaAllocation_T* Allocation = nullptr;
	VulkanGpuMemoryBlockRecord* ParentMemoryBlock = nullptr;
	VkImageCreateFlags ImageFlags = 0;
	VulkanGpuMemoryAllocator* Owner = nullptr;
	void* CpuMappedAddress = nullptr;
	bool bPendingRelease = false;
	bool bRecordingSlotOwned = false;
	RhiRecordingResourceLifetime RecordingLifetime;

	VulkanGpuAllocationRecord() noexcept = default;
	~VulkanGpuAllocationRecord() noexcept;

	VulkanGpuAllocationRecord(const VulkanGpuAllocationRecord&) = delete;
	VulkanGpuAllocationRecord& operator=(const VulkanGpuAllocationRecord&) = delete;
	VulkanGpuAllocationRecord(VulkanGpuAllocationRecord&&) = delete;
	VulkanGpuAllocationRecord& operator=(VulkanGpuAllocationRecord&&) = delete;

	// The command slot retains its upload pages through its queue token, so recordings never look them up.
	bool IsExposed() const noexcept { return !bRecordingSlotOwned && !bPendingRelease; }
};

VulkanGpuAllocationRecord* GetVulkanGpuAllocationRecord(RhiOwnedResourceHandle handle) noexcept;
RhiResourceHandle GetVulkanResourceHandle(const VulkanGpuAllocationRecord& record) noexcept;
VulkanGpuMemoryBlockRecord* GetVulkanGpuMemoryBlockRecord(RhiOwnedMemoryBlockHandle handle) noexcept;
