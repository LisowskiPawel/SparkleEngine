#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Resources/FrameGraphPhysicalResource.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class DynamicRhi;

class FrameGraphTransientAllocator final
{
public:
	explicit FrameGraphTransientAllocator(DynamicRhi& rhi) noexcept;
	~FrameGraphTransientAllocator() = default;

	FrameGraphTransientAllocator(const FrameGraphTransientAllocator&) = delete;
	FrameGraphTransientAllocator& operator=(const FrameGraphTransientAllocator&) = delete;
	FrameGraphTransientAllocator(FrameGraphTransientAllocator&&) = delete;
	FrameGraphTransientAllocator& operator=(FrameGraphTransientAllocator&&) = delete;

	void Reset() noexcept;
	// Returns true when replacing backing allocations; their native states restart.
	bool Prepare(std::span<const FrameGraphTransientResourcePlan> plan) noexcept;
	const FrameGraphPhysicalResource& Materialize(std::size_t index, const FrameGraphResourceMetadata& metadata);

private:
	struct AllocationRecord
	{
		FrameGraphTransientAllocation Plan;
		FrameGraphPhysicalResource Access;
		RhiOwnedResourceHandle ownedResource = {};
		bool bMaterialized = false;
	};

	void CreateAllocation(AllocationRecord& allocation, const FrameGraphResourceMetadata& metadata);
	RhiOwnedMemoryBlockHandle GetOrCreateMemoryBlock(const FrameGraphTransientAllocation& physical);

	DynamicRhi& m_rhi;
	std::vector<std::optional<RhiOwnedMemoryBlockHandle>> m_memoryBlocks;
	std::vector<AllocationRecord> m_allocations;
};
