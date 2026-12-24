#pragma once

#include "Commands/RecordingUploadCursor.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <memory>
#include <vector>

class VulkanGpuMemoryAllocator;
class VulkanRhi;
struct VulkanGpuAllocationRecord;

class VulkanRecordingUploadPage final
{
public:
	VulkanRecordingUploadPage(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, std::uint64_t capacityInBytes) noexcept;
	~VulkanRecordingUploadPage() noexcept;

	VulkanRecordingUploadPage(const VulkanRecordingUploadPage&) = delete;
	VulkanRecordingUploadPage& operator=(const VulkanRecordingUploadPage&) = delete;
	VulkanRecordingUploadPage(VulkanRecordingUploadPage&&) = delete;
	VulkanRecordingUploadPage& operator=(VulkanRecordingUploadPage&&) = delete;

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
