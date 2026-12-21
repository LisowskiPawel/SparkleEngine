#include "PCH.h"
#include "Renderer/Private/FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <algorithm>
#include <cassert>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogFrameGraphTransientAllocator, "Renderer.FrameGraph");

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
		allocation.Access.ReleaseViews(descriptors);
		if (allocation.ownedResource)
		{
			resources.ReleaseOwnedResource(allocation.ownedResource);
		}
	}
	for (MemoryBlockRecord& block : m_memoryBlocks)
	{
		resources.ReleaseTransientMemoryBlock(block.memoryBlock);
	}
	m_allocations.clear();
	m_memoryBlocks.clear();
	m_planEntries.clear();
}

bool FrameGraphTransientAllocator::Prepare(std::span<const FrameGraphTransientResourcePlan> plan) noexcept
{
	std::vector<PlanEntry> planEntries;
	planEntries.reserve(plan.size());
	for (const FrameGraphTransientResourcePlan& resource : plan)
	{
		planEntries.push_back(
			PlanEntry{
				.handle = resource.handle,
				.physicalBlockIndex = resource.physicalAllocation.physicalBlockIndex,
				.textureDesc = resource.physicalAllocation.textureResourceDesc,
				.bufferDesc = resource.physicalAllocation.bufferResourceDesc,
				.bRequiresShaderResourceView = resource.lifetime.bRequiresShaderResourceView,
				.bRequiresUnorderedAccessView = RequiresUnorderedAccessView(resource)
			});
	}

	if (planEntries == m_planEntries)
	{
		return false;
	}

	Reset();
	m_planEntries = std::move(planEntries);
	return true;
}

const FrameGraphResourceAccess& FrameGraphTransientAllocator::Materialize(const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata)
{
	if (const AllocationRecord* existingAllocation = FindAllocation(transientPlan.handle))
	{
		return existingAllocation->Access;
	}

	m_allocations.push_back(CreateAllocationRecord(transientPlan, metadata));
	return m_allocations.back().Access;
}

const FrameGraphTransientAllocator::AllocationRecord* FrameGraphTransientAllocator::FindAllocation(FrameGraphResourceHandle handle) const noexcept
{
	const auto it = std::find_if(m_allocations.begin(), m_allocations.end(), [handle](const AllocationRecord& allocation) { return allocation.handle == handle; });

	return it != m_allocations.end() ? &(*it) : nullptr;
}

RhiOwnedMemoryBlockHandle FrameGraphTransientAllocator::GetOrCreateMemoryBlock(const FrameGraphTransientResourcePlan& transientPlan)
{
	const std::uint32_t blockIndex = transientPlan.physicalAllocation.physicalBlockIndex;
	const auto blockIt = std::find_if(m_memoryBlocks.begin(), m_memoryBlocks.end(), [blockIndex](const MemoryBlockRecord& block) { return block.physicalBlockIndex == blockIndex; });
	if (blockIt != m_memoryBlocks.end())
	{
		return blockIt->memoryBlock;
	}

	const std::wstring debugName = L"FG_TransientBlock_" + std::to_wstring(blockIndex);

	const RhiOwnedMemoryBlockHandle memoryBlock = m_renderHardwareInterface.GetResourceService().CreateTransientMemoryBlock(
		transientPlan.physicalAllocation.pool,
		transientPlan.physicalAllocation.sizeInBytes,
		transientPlan.physicalAllocation.alignment,
		debugName);

	m_memoryBlocks.push_back(MemoryBlockRecord{.physicalBlockIndex = blockIndex, .memoryBlock = memoryBlock});
	return memoryBlock;
}

FrameGraphTransientAllocator::AllocationRecord FrameGraphTransientAllocator::CreateAllocationRecord(const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata)
{
	assert(transientPlan.handle.IsValid());
	assert(transientPlan.physicalAllocation.sizeInBytes > 0);
	assert(transientPlan.physicalAllocation.alignment > 0);

	AllocationRecord allocation;
	allocation.handle = transientPlan.handle;
	const RhiOwnedMemoryBlockHandle memoryBlock = GetOrCreateMemoryBlock(transientPlan);

	switch (metadata.kind)
	{
		case FrameGraphResourceKind::DepthStencil:
		case FrameGraphResourceKind::ColorRenderTarget:
			CreateTextureAllocation(allocation, transientPlan, metadata, memoryBlock);
			break;
		case FrameGraphResourceKind::Buffer:
			CreateBufferAllocation(allocation, transientPlan, metadata, memoryBlock);
			break;
		default:
			Diagnostics::Fatal(LogFrameGraphTransientAllocator, __FILE__, __LINE__, "FrameGraphTransientAllocator: unsupported transient resource kind for heap-backed allocation");
			break;
	}

	allocation.Access.resource = m_renderHardwareInterface.GetResourceService().GetResourceHandle(allocation.ownedResource);
	const FrameGraphResourceViewRequirements requirements{
		.bRenderTarget = transientPlan.physicalAllocation.textureResourceDesc.bAllowRenderTarget,
		.bShaderRead = transientPlan.lifetime.bRequiresShaderResourceView,
		.bUnorderedAccess = RequiresUnorderedAccessView(transientPlan)
	};
	allocation.Access.EnsureViews(metadata, requirements, m_renderHardwareInterface.GetDescriptorService());
	return allocation;
}
