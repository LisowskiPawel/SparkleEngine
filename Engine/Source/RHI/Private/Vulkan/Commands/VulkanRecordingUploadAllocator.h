#pragma once

#include "Commands/RecordingUploadCursor.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <memory>
#include <vector>

class VulkanGpuMemoryAllocator;
class VulkanDevice;
struct VulkanGpuAllocationRecord;

class VulkanRecordingUploadAllocator final
{
public:
	VulkanRecordingUploadAllocator(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, std::uint64_t capacityInBytes) noexcept;
	~VulkanRecordingUploadAllocator() noexcept;

	VulkanRecordingUploadAllocator(const VulkanRecordingUploadAllocator&) = delete;
	VulkanRecordingUploadAllocator& operator=(const VulkanRecordingUploadAllocator&) = delete;
	VulkanRecordingUploadAllocator(VulkanRecordingUploadAllocator&&) = delete;
	VulkanRecordingUploadAllocator& operator=(VulkanRecordingUploadAllocator&&) = delete;

	void Reset() noexcept { m_cursor = {}; }
	VkDescriptorBufferInfo AllocateAndCopy(const void* data, std::uint32_t sizeInBytes) noexcept;

private:
	bool AddPage(VkDeviceSize capacityInBytes);

	std::vector<std::unique_ptr<VulkanGpuAllocationRecord>> m_pages;
	VulkanGpuMemoryAllocator* m_memoryAllocator = nullptr;
	RecordingUploadCursor m_cursor;
	std::uint64_t m_capacityInBytes = 0;
	VkDeviceSize m_alignment = 1;
};
