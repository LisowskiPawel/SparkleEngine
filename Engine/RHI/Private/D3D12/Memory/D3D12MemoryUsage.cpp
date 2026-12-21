#include "PCH.h"

#include "D3D12/Memory/D3D12MemoryUsage.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"

#include <D3D12MemAlloc.h>

#include <cstdint>

static std::uint64_t GetBudgetBytesForResidency(RhiMemoryResidencyClass residencyClass, const D3D12MA::Budget& localBudget, const D3D12MA::Budget& nonLocalBudget) noexcept
{
	switch (residencyClass)
	{
		case RhiMemoryResidencyClass::HostUpload:
		case RhiMemoryResidencyClass::HostReadback:
			return nonLocalBudget.BudgetBytes != 0 ? nonLocalBudget.BudgetBytes : localBudget.BudgetBytes;
		case RhiMemoryResidencyClass::DeviceLocal:
		case RhiMemoryResidencyClass::Transient:
		default:
			return localBudget.BudgetBytes;
	}
}

void D3D12MemoryUsage::QueryBudget(D3D12MA::Allocator& allocator, D3D12MA::Budget& localBudget, D3D12MA::Budget& nonLocalBudget, RhiMemoryUsageSnapshot& snapshot)
{
	allocator.GetBudget(&localBudget, &nonLocalBudget);

	snapshot.AllocatorBackend = ERhiMemoryAllocatorBackend::D3D12Managed;
	snapshot.bHasBudgetData = true;
	snapshot.bHasDelayedDestructionTracking = false;
	snapshot.TotalUsedBytes = localBudget.Stats.AllocationBytes + nonLocalBudget.Stats.AllocationBytes;
	snapshot.TotalAllocatedBytes = localBudget.Stats.BlockBytes + nonLocalBudget.Stats.BlockBytes;
	snapshot.TotalBudgetBytes = localBudget.BudgetBytes + nonLocalBudget.BudgetBytes;
	snapshot.ApiUsageBytes = localBudget.UsageBytes + nonLocalBudget.UsageBytes;
}

static void AddAllocation(
	D3D12MA::Allocation& allocation,
	RhiMemoryCategory category,
	RhiMemoryResidencyClass residency,
	std::uint64_t resourceCount,
	bool bAliasingHeap,
	const D3D12MA::Budget& localBudget,
	const D3D12MA::Budget& nonLocalBudget,
	RhiMemoryCategoryAggregation& usage)
{
	const auto bytes = allocation.GetSize();
	const auto* heap = allocation.GetHeap();
	usage.Add({
		.Category = category,
		.ResidencyClass = residency,
		.UsedBytes = bytes,
		.AllocatedBytes = bytes,
		.ResourceCount = resourceCount,
		.NativeBlock = reinterpret_cast<std::uintptr_t>(heap),
		.BudgetBytes = GetBudgetBytesForResidency(residency, localBudget, nonLocalBudget),
		.bPlaced = bAliasingHeap || heap != nullptr,
		.bDedicatedBlock = heap == nullptr
	});
}

void D3D12MemoryUsage::Accumulate(
	std::span<D3D12GpuAllocationRecord* const> allocations,
	std::span<D3D12GpuHeapRecord* const> heaps,
	const D3D12MA::Budget& localBudget,
	const D3D12MA::Budget& nonLocalBudget,
	RhiMemoryCategoryAggregation& usage)
{
	for (const auto* record : allocations)
	{
		const bool bHasAllocation = record && record->Allocation;
		if (bHasAllocation && !record->ParentHeap)
		{
			AddAllocation(*record->Allocation.Get(), record->Category, record->ResidencyClass, record->Resource != nullptr, false, localBudget, nonLocalBudget, usage);
		}
	}
	for (const auto* record : heaps)
	{
		if (record && record->Allocation)
		{
			AddAllocation(*record->Allocation.Get(), record->Category, record->ResidencyClass, record->AliasingResourceCount, true, localBudget, nonLocalBudget, usage);
		}
	}
}
