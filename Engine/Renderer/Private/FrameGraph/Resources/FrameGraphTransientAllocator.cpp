#include "Renderer/Private/FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "FrameGraph/FrameGraphResourceTypes.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <algorithm>
#include <cassert>
#include <string>

FrameGraphTransientAllocator::FrameGraphTransientAllocator(RenderHardwareInterface& renderHardwareInterface) noexcept :
	m_renderHardwareInterface(renderHardwareInterface)
{
}

void FrameGraphTransientAllocator::Reset() noexcept
{
	RhiDescriptorService& descriptors = m_renderHardwareInterface.GetDescriptorService();
	RhiResourceService& resources = m_renderHardwareInterface.GetResourceService();
	for (AllocationRecord& allocation : m_allocations)
	{
		if (allocation.bMaterialized)
		{
			allocation.Access.ReleaseViews(descriptors);
		}
		if (allocation.ownedResource)
		{
			resources.ReleaseOwnedResource(allocation.ownedResource);
		}
	}
	for (const auto& block : m_memoryBlocks)
	{
		if (block)
		{
			resources.ReleaseTransientMemoryBlock(*block);
		}
	}
	m_allocations.clear();
	m_memoryBlocks.clear();
}

bool FrameGraphTransientAllocator::Prepare(std::span<const FrameGraphTransientResourcePlan> plan) noexcept
{
	if (std::ranges::equal(plan, m_allocations, {}, &FrameGraphTransientResourcePlan::allocation, &AllocationRecord::Plan))
	{
		return false;
	}

	Reset();
	m_allocations.reserve(plan.size());
	std::size_t blockCount = 0;
	for (const FrameGraphTransientResourcePlan& resource : plan)
	{
		const auto block = resource.allocation.physicalBlockIndex;
		assert(block < plan.size());
		blockCount = (std::max)(blockCount, static_cast<std::size_t>(block) + 1);
		m_allocations.push_back({.Plan = resource.allocation});
	}
	m_memoryBlocks.resize(blockCount);
	return true;
}

const FrameGraphResourceAccess& FrameGraphTransientAllocator::Materialize(std::size_t index, const FrameGraphResourceMetadata& metadata)
{
	auto& allocation = m_allocations[index];
	assert(allocation.Plan.handle == metadata.handle);
	if (!allocation.bMaterialized)
	{
		CreateAllocation(allocation, metadata);
		allocation.bMaterialized = true;
	}
	return allocation.Access;
}

RhiOwnedMemoryBlockHandle FrameGraphTransientAllocator::GetOrCreateMemoryBlock(const FrameGraphTransientAllocation& physical)
{
	auto& block = m_memoryBlocks[physical.physicalBlockIndex];
	if (!block)
	{
		const auto debugName = L"FG_TransientBlock_" + std::to_wstring(physical.physicalBlockIndex);
		block = m_renderHardwareInterface.GetResourceService().CreateTransientMemoryBlock(physical.pool, physical.sizeInBytes, physical.alignment, debugName);
	}
	return *block;
}

void FrameGraphTransientAllocator::CreateAllocation(AllocationRecord& allocation, const FrameGraphResourceMetadata& metadata)
{
	const FrameGraphTransientAllocation& plan = allocation.Plan;
	assert(plan.sizeInBytes > 0 && plan.alignment > 0);
	const RhiOwnedMemoryBlockHandle memoryBlock = GetOrCreateMemoryBlock(plan);
	auto& resources = m_renderHardwareInterface.GetResourceService();
	const std::wstring debugName(metadata.debugName.begin(), metadata.debugName.end());

	if (plan.pool == RhiTransientAllocationPool::Buffer)
	{
		const RhiTransientBufferAllocationDesc desc{.ResourceDesc = plan.bufferResourceDesc, .InitialState = plan.initialState};
		allocation.ownedResource = resources.CreateAliasingBufferResource(memoryBlock, 0, desc, debugName);
	}
	else
	{
		const RhiTransientTextureAllocationDesc desc{.ResourceDesc = plan.textureResourceDesc, .ClearValue = plan.optimizedClearValue, .InitialState = plan.initialState};
		allocation.ownedResource = resources.CreateAliasingTextureResource(memoryBlock, 0, desc, debugName);
	}

	allocation.Access.resource = resources.GetResourceHandle(allocation.ownedResource);
	allocation.Access.EnsureViews(metadata, plan.views, m_renderHardwareInterface.GetDescriptorService());
}
