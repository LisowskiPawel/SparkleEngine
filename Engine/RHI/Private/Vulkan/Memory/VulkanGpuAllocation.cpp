#include <vk_mem_alloc.h>

#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

VulkanGpuMemoryBlockRecord::~VulkanGpuMemoryBlockRecord() noexcept
{
	if (Allocation != nullptr)
	{
		vmaFreeMemory(Allocator, Allocation);
	}
}

VulkanGpuAllocationRecord::~VulkanGpuAllocationRecord() noexcept
{
	if (Owner != nullptr)
	{
		Owner->DestroyAllocation(*this);
	}
	if (ParentMemoryBlock != nullptr)
	{
		--ParentMemoryBlock->AliasingResourceCount;
	}
}

VulkanGpuAllocationRecord* GetVulkanGpuAllocationRecord(RhiOwnedResourceHandle handle) noexcept
{
	return static_cast<VulkanGpuAllocationRecord*>(handle.Value);
}

RhiResourceHandle GetVulkanResourceHandle(const VulkanGpuAllocationRecord& record) noexcept
{
	const auto& native = record.Native;
	return native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer ? RhiResourceHandle{native.Buffer} : RhiResourceHandle{native.Image};
}

VulkanGpuMemoryBlockRecord* GetVulkanGpuMemoryBlockRecord(RhiOwnedMemoryBlockHandle handle) noexcept
{
	return static_cast<VulkanGpuMemoryBlockRecord*>(handle.Value);
}
