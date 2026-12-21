#include "Memory/RhiMemoryCategoryAggregation.h"

#include <algorithm>

RhiMemoryCategoryAggregation::RhiMemoryCategoryAggregation(RhiMemoryUsageSnapshot& snapshot) noexcept :
    m_snapshot(snapshot)
{
}

void RhiMemoryCategoryAggregation::Add(const RhiMemoryAllocationUsage& allocation)
{
	if (allocation.bPlaced)
	{
		m_snapshot.PlacedUsageBytes += allocation.AllocatedBytes;
	}
	else
	{
		m_snapshot.CommittedUsageBytes += allocation.AllocatedBytes;
	}
	if (allocation.ResidencyClass == RhiMemoryResidencyClass::Transient || allocation.Category == RhiMemoryCategory::TransientResource)
	{
		m_snapshot.TransientUsageBytes += allocation.AllocatedBytes;
	}

	auto& category = FindOrCreateCategory(allocation.Category, allocation.ResidencyClass);
	++category.Stats.AllocationCount;
	category.Stats.ResourceCount += allocation.ResourceCount;
	category.Stats.UsedBytes += allocation.UsedBytes;
	category.Stats.AllocatedBytes += allocation.AllocatedBytes;

	if ((category.BudgetsCounted & allocation.BudgetBit) == 0)
	{
		category.BudgetsCounted |= allocation.BudgetBit;
		category.Stats.BudgetBytes += allocation.BudgetBytes;
	}

	const BlockIdentity block{allocation.NativeBlock, allocation.BudgetBit};
	if (allocation.bDedicatedBlock)
	{
		++category.Stats.BlockCount;
	}
	else if (std::ranges::find(category.Blocks, block) == category.Blocks.end())
	{
		category.Blocks.push_back(block);
		++category.Stats.BlockCount;
	}
}

void RhiMemoryCategoryAggregation::Publish()
{
	m_snapshot.CategoryStats.reserve(m_categories.size());
	for (const auto& category : m_categories)
	{
		m_snapshot.CategoryStats.push_back(category.Stats);
	}
}

RhiMemoryCategoryAggregation::CategoryUsage& RhiMemoryCategoryAggregation::FindOrCreateCategory(RhiMemoryCategory category, RhiMemoryResidencyClass residency)
{
	const auto existing = std::ranges::find_if(m_categories, [category, residency](const CategoryUsage& usage) { return usage.Stats.Category == category && usage.Stats.ResidencyClass == residency; });
	if (existing != m_categories.end())
	{
		return *existing;
	}
	auto& usage = m_categories.emplace_back();
	usage.Stats.Category = category;
	usage.Stats.ResidencyClass = residency;
	return usage;
}
