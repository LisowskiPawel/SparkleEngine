#pragma once

#include "Memory/RhiMemoryCategoryAggregation.h"
#include "Vulkan/VulkanIncludes.h"

#include <span>

struct VmaAllocator_T;
struct VmaBudget;
struct VulkanGpuAllocationRecord;
struct VulkanGpuMemoryBlockRecord;

namespace VulkanMemoryUsage
{
	void QueryBudget(VmaAllocator_T* allocator, std::span<VmaBudget, VK_MAX_MEMORY_HEAPS> heapBudgets, RhiMemoryUsageSnapshot& snapshot);
	// Live record spans remain borrowed under the allocator's records mutex.
	void Accumulate(
	    VmaAllocator_T* allocator,
	    std::span<VulkanGpuAllocationRecord* const> allocations,
	    std::span<VulkanGpuMemoryBlockRecord* const> blocks,
	    std::span<const VmaBudget, VK_MAX_MEMORY_HEAPS> heapBudgets,
	    RhiMemoryCategoryAggregation& usage);
}
