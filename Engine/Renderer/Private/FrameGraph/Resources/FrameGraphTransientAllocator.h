#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/FrameGraphResourceAccess.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class RenderHardwareInterface;

class FrameGraphTransientAllocator final
{
public:
	explicit FrameGraphTransientAllocator(RenderHardwareInterface& renderHardwareInterface) noexcept;
	~FrameGraphTransientAllocator() = default;

	FrameGraphTransientAllocator(const FrameGraphTransientAllocator&) = delete;
	FrameGraphTransientAllocator& operator=(const FrameGraphTransientAllocator&) = delete;
	FrameGraphTransientAllocator(FrameGraphTransientAllocator&&) = delete;
	FrameGraphTransientAllocator& operator=(FrameGraphTransientAllocator&&) = delete;

	void Reset() noexcept;
	// Returns true when replacing backing allocations; their native states restart.
	bool Prepare(std::span<const FrameGraphTransientResourcePlan> plan) noexcept;
	const FrameGraphResourceAccess& Materialize(std::size_t index, const FrameGraphResourceMetadata& metadata);

private:
	struct PlanEntry
	{
		FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
		FrameGraphTransientResourcePlan::PhysicalAllocationPlan physical;
		FrameGraphResourceViewRequirements views;
		bool operator==(const PlanEntry&) const = default;
	};

	struct AllocationRecord
	{
		PlanEntry Plan;
		FrameGraphResourceAccess Access;
		RhiOwnedResourceHandle ownedResource = {};
		bool bMaterialized = false;
	};

	static PlanEntry DescribeAllocation(const FrameGraphTransientResourcePlan& transientPlan) noexcept;
	void CreateAllocation(AllocationRecord& allocation, const FrameGraphResourceMetadata& metadata);
	RhiOwnedMemoryBlockHandle GetOrCreateMemoryBlock(const FrameGraphTransientResourcePlan::PhysicalAllocationPlan& physical);

	RenderHardwareInterface& m_renderHardwareInterface;
	std::vector<std::optional<RhiOwnedMemoryBlockHandle>> m_memoryBlocks;
	std::vector<AllocationRecord> m_allocations;
};
