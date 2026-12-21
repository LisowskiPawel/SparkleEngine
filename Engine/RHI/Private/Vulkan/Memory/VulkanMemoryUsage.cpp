#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Memory/VulkanMemoryUsage.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <vk_mem_alloc.h>

namespace VulkanMemoryUsage
{
	void QueryBudget(VmaAllocator_T* allocator, std::span<VmaBudget, VK_MAX_MEMORY_HEAPS> heapBudgets, RhiMemoryUsageSnapshot& snapshot)
	{
		const VkPhysicalDeviceMemoryProperties* memoryProperties = nullptr;
		vmaGetMemoryProperties(allocator, &memoryProperties);
		vmaGetHeapBudgets(allocator, heapBudgets.data());
		snapshot.AllocatorBackend = ERhiMemoryAllocatorBackend::VulkanManaged;
		snapshot.bHasBudgetData = true;
		snapshot.bHasDelayedDestructionTracking = true;
		for (std::uint32_t heapIndex = 0; heapIndex < memoryProperties->memoryHeapCount; ++heapIndex)
		{
			snapshot.TotalUsedBytes += heapBudgets[heapIndex].statistics.allocationBytes;
			snapshot.TotalAllocatedBytes += heapBudgets[heapIndex].statistics.blockBytes;
			snapshot.TotalBudgetBytes += heapBudgets[heapIndex].budget;
			snapshot.ApiUsageBytes += heapBudgets[heapIndex].usage;
		}
	}

	static void AddAllocation(
	    VmaAllocator_T* allocator,
	    VmaAllocation allocation,
	    RhiMemoryAllocationUsage usage,
	    const VkPhysicalDeviceMemoryProperties& memoryProperties,
	    std::span<const VmaBudget, VK_MAX_MEMORY_HEAPS> heapBudgets,
	    RhiMemoryCategoryAggregation& categories)
	{
		VmaAllocationInfo allocationInfo{};
		vmaGetAllocationInfo(allocator, allocation, &allocationInfo);
		const auto heapIndex = memoryProperties.memoryTypes[allocationInfo.memoryType].heapIndex;
		usage.NativeBlock = reinterpret_cast<std::uintptr_t>(allocationInfo.deviceMemory);
		static_assert(VK_MAX_MEMORY_HEAPS <= 32);
		usage.BudgetBit = std::uint32_t{1} << heapIndex;
		usage.BudgetBytes = heapBudgets[heapIndex].budget;
		categories.Add(usage);
	}

	void Accumulate(
	    VmaAllocator_T* allocator,
	    std::span<VulkanGpuAllocationRecord* const> allocations,
	    std::span<VulkanGpuMemoryBlockRecord* const> blocks,
	    std::span<const VmaBudget, VK_MAX_MEMORY_HEAPS> heapBudgets,
	    RhiMemoryCategoryAggregation& categories)
	{
		const VkPhysicalDeviceMemoryProperties* memoryProperties = nullptr;
		vmaGetMemoryProperties(allocator, &memoryProperties);
		for (const auto* record : allocations)
		{
			const bool bHasAllocation = record && record->Allocation;
			if (bHasAllocation && !record->ParentMemoryBlock)
			{
				const RhiMemoryAllocationUsage usage{
					.Category = record->Category, .ResidencyClass = record->ResidencyClass,
					.UsedBytes = record->UsedBytes, .AllocatedBytes = record->AllocatedBytes, .ResourceCount = 1};
				AddAllocation(allocator, record->Allocation, usage, *memoryProperties, heapBudgets, categories);
			}
		}
		for (const auto* record : blocks)
		{
			if (record && record->Allocation)
			{
				const RhiMemoryAllocationUsage usage{
					.Category = record->Category, .ResidencyClass = record->ResidencyClass,
					.UsedBytes = record->UsedBytes, .AllocatedBytes = record->AllocatedBytes,
					.ResourceCount = record->AliasingResourceCount, .bPlaced = true};
				AddAllocation(allocator, record->Allocation, usage, *memoryProperties, heapBudgets, categories);
			}
		}
	}
}
