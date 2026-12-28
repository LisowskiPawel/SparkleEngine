// The Vulkan objects behind one buffer or image.

#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

VulkanGpuAllocationRecord::~VulkanGpuAllocationRecord() noexcept
{
	const bool bHasOwner = Owner != nullptr;
	if (bHasOwner)
	{
		static_cast<VulkanGpuMemoryAllocator*>(Owner)->DestroyResource(*this);
	}
}
