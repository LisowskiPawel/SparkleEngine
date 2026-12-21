#pragma once

#include "Memory/RhiMemoryCategoryAggregation.h"

#include <span>

struct D3D12GpuAllocationRecord;
struct D3D12GpuHeapRecord;

namespace D3D12MA
{
	class Allocator;
	struct Budget;
}

namespace D3D12MemoryUsage
{
	void QueryBudget(D3D12MA::Allocator& allocator, D3D12MA::Budget& localBudget, D3D12MA::Budget& nonLocalBudget, RhiMemoryUsageSnapshot& snapshot);
	// Live records remain borrowed under the allocator's records mutex.
	void Accumulate(
		std::span<D3D12GpuAllocationRecord* const> allocations,
		std::span<D3D12GpuHeapRecord* const> heaps,
		const D3D12MA::Budget& localBudget,
		const D3D12MA::Budget& nonLocalBudget,
		RhiMemoryCategoryAggregation& usage);
}
