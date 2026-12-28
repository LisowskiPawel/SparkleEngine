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
	// Allocation queries and native interop use these without copying them into each recording command.
	VkFlags Usage = 0;
	VkFormat ImageFormat = VK_FORMAT_UNDEFINED;
	VkImageCreateFlags ImageFlags = 0;
	VkDeviceAddress AccelerationStructureAddress = 0;

	// The image belongs to a swap chain, which also destroys it.
	bool bExternalImage = false;
};
