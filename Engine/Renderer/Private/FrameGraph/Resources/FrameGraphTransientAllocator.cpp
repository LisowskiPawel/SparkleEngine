#include "PCH.h"
#include "Renderer/Private/FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "FrameGraph/FrameGraphResourceTypes.h"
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

FrameGraphTransientAllocator::PlanEntry FrameGraphTransientAllocator::DescribeAllocation(const FrameGraphTransientResourcePlan& transientPlan) noexcept
{
	return {
		.handle = transientPlan.handle,
		.physicalBlockIndex = transientPlan.physicalAllocation.physicalBlockIndex,
		.textureDesc = transientPlan.physicalAllocation.textureResourceDesc,
		.bufferDesc = transientPlan.physicalAllocation.bufferResourceDesc,
		.bRequiresShaderResourceView = transientPlan.lifetime.bRequiresShaderResourceView,
		.bRequiresUnorderedAccessView = RequiresUnorderedAccessView(transientPlan)
	};
}

bool FrameGraphTransientAllocator::Prepare(std::span<const FrameGraphTransientResourcePlan> plan) noexcept
{
	if (std::ranges::equal(plan, m_allocations, {}, DescribeAllocation, &AllocationRecord::Plan))
	{
		return false;
	}

	Reset();
	m_allocations.reserve(plan.size());
	std::size_t blockCount = 0;
	for (const FrameGraphTransientResourcePlan& resource : plan)
	{
		const auto key = DescribeAllocation(resource);
		assert(key.physicalBlockIndex < plan.size());
		blockCount = (std::max)(blockCount, static_cast<std::size_t>(key.physicalBlockIndex) + 1);
		m_allocations.push_back({.Plan = key});
	}
	m_memoryBlocks.resize(blockCount);
	return true;
}

const FrameGraphResourceAccess& FrameGraphTransientAllocator::Materialize(
	std::size_t index, const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata)
{
	auto& allocation = m_allocations[index];
	assert(allocation.Plan.handle == transientPlan.handle);
	if (!allocation.bMaterialized)
	{
		CreateAllocation(allocation, transientPlan, metadata);
		allocation.bMaterialized = true;
	}
	return allocation.Access;
}

RhiOwnedMemoryBlockHandle FrameGraphTransientAllocator::GetOrCreateMemoryBlock(const FrameGraphTransientResourcePlan& transientPlan)
{
	const auto& physical = transientPlan.physicalAllocation;
	auto& block = m_memoryBlocks[physical.physicalBlockIndex];
	if (!block)
	{
		const auto debugName = L"FG_TransientBlock_" + std::to_wstring(physical.physicalBlockIndex);
		block = m_renderHardwareInterface.GetResourceService().CreateTransientMemoryBlock(physical.pool, physical.sizeInBytes, physical.alignment, debugName);
	}
	return *block;
}

void FrameGraphTransientAllocator::CreateAllocation(AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata)
{
	assert(transientPlan.handle.IsValid());
	assert(transientPlan.physicalAllocation.sizeInBytes > 0);
	assert(transientPlan.physicalAllocation.alignment > 0);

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
}
