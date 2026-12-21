#pragma once

#include "Memory/RhiMemoryDiagnostics.h"

#include <cstdint>
#include <vector>

struct RhiMemoryAllocationUsage final
{
	RhiMemoryCategory Category;
	RhiMemoryResidencyClass ResidencyClass;
	std::uint64_t UsedBytes;
	std::uint64_t AllocatedBytes;
	std::uint64_t ResourceCount;
	std::uintptr_t NativeBlock = 0;
	std::uint64_t BudgetBytes = 0;
	// The backend uses one bit per native budget in a category.
	std::uint32_t BudgetBit = 1;
	bool bPlaced = false;
	bool bDedicatedBlock = false;
};

class RhiMemoryCategoryAggregation final
{
public:
	explicit RhiMemoryCategoryAggregation(RhiMemoryUsageSnapshot& snapshot) noexcept;
	void Add(const RhiMemoryAllocationUsage& allocation);
	void Publish();

private:
	struct BlockIdentity
	{
		std::uintptr_t NativeBlock;
		std::uint32_t BudgetBit;
		bool operator==(const BlockIdentity&) const = default;
	};

	struct CategoryUsage
	{
		RhiMemoryCategoryStats Stats;
		std::vector<BlockIdentity> Blocks;
		std::uint32_t BudgetsCounted = 0;
	};

	CategoryUsage& FindOrCreateCategory(RhiMemoryCategory category, RhiMemoryResidencyClass residency);

	RhiMemoryUsageSnapshot& m_snapshot;
	std::vector<CategoryUsage> m_categories;
};
