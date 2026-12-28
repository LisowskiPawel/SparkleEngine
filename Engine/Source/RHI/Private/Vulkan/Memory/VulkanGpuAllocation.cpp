// The Vulkan objects behind one buffer or image.

#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

VulkanGpuAllocationRecord::~VulkanGpuAllocationRecord() noexcept
{
	if (Owner != nullptr)
	{
		static_cast<VulkanGpuMemoryAllocator*>(Owner)->DestroyResource(*this);
	}
}
