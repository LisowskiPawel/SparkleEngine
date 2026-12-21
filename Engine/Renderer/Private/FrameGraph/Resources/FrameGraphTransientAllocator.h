#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/FrameGraphResourceAccess.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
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
	const FrameGraphResourceAccess& Materialize(const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata);

private:
	struct AllocationRecord
	{
		FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
		FrameGraphResourceAccess Access;
		RhiOwnedResourceHandle ownedResource = {};
	};

	const AllocationRecord* FindAllocation(FrameGraphResourceHandle handle) const noexcept;

	struct PlanEntry
	{
		FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
		std::uint32_t physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX;
		RhiTextureResourceDesc textureDesc = {};
		RhiBufferResourceDesc bufferDesc = {};
		bool bRequiresShaderResourceView = false;
		bool bRequiresUnorderedAccessView = false;
		bool operator==(const PlanEntry&) const = default;
	};

	struct MemoryBlockRecord
	{
		std::uint32_t physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX;
		RhiOwnedMemoryBlockHandle memoryBlock = {};
	};

	static bool RequiresUnorderedAccessView(const FrameGraphTransientResourcePlan& transientPlan) noexcept;
	void CreateTextureAllocation(AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata, RhiOwnedMemoryBlockHandle memoryBlock);
	void CreateBufferAllocation(AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata, RhiOwnedMemoryBlockHandle memoryBlock);

	AllocationRecord CreateAllocationRecord(const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata);
	RhiOwnedMemoryBlockHandle GetOrCreateMemoryBlock(const FrameGraphTransientResourcePlan& transientPlan);

	RenderHardwareInterface& m_renderHardwareInterface;
	std::vector<PlanEntry> m_planEntries;
	std::vector<MemoryBlockRecord> m_memoryBlocks;
	std::vector<AllocationRecord> m_allocations;
};
