// The Vulkan objects behind one buffer or image.

#pragma once

#include "Memory/GpuMemoryAllocator.h"
#include "Vulkan/Memory/VulkanRecordingResource.h"

struct VmaAllocation_T;

struct VulkanGpuAllocationRecord final : GpuAllocationRecord
{
	~VulkanGpuAllocationRecord() noexcept override;

	VulkanRecordingResource Native;
	// Null for an image of a swap chain.
	VmaAllocation_T* Allocation = nullptr;
	VkImageCreateFlags ImageFlags = 0;

	// The image belongs to a swap chain, which also destroys it.
	bool bExternalImage = false;
};
