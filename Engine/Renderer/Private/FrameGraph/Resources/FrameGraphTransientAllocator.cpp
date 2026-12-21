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
	const auto& texture = transientPlan.physicalAllocation.textureResourceDesc;
	const bool bUnorderedAccess = !texture.bAllowDepthStencil && transientPlan.lifetime.bRequiresUnorderedAccessView;
	return {
		.handle = transientPlan.handle,
		.physical = transientPlan.physicalAllocation,
		.views = {.bRenderTarget = texture.bAllowRenderTarget, .bShaderRead = transientPlan.lifetime.bRequiresShaderResourceView, .bUnorderedAccess = bUnorderedAccess}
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
		const auto block = resource.physicalAllocation.physicalBlockIndex;
		assert(block < plan.size());
		blockCount = (std::max)(blockCount, static_cast<std::size_t>(block) + 1);
		m_allocations.push_back({.Plan = DescribeAllocation(resource)});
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

RhiOwnedMemoryBlockHandle FrameGraphTransientAllocator::GetOrCreateMemoryBlock(const FrameGraphTransientResourcePlan::PhysicalAllocationPlan& physical)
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
	const auto& physical = allocation.Plan.physical;
	assert(physical.sizeInBytes > 0 && physical.alignment > 0);
	const RhiOwnedMemoryBlockHandle memoryBlock = GetOrCreateMemoryBlock(physical);
	auto& resources = m_renderHardwareInterface.GetResourceService();
	std::wstring debugName(metadata.debugName.begin(), metadata.debugName.end());

	switch (metadata.kind)
	{
		case FrameGraphResourceKind::DepthStencil:
		case FrameGraphResourceKind::ColorRenderTarget:
		{
			const RhiTransientTextureAllocationDesc desc{.ResourceDesc = physical.textureResourceDesc, .ClearValue = physical.optimizedClearValue, .InitialState = physical.initialState};
			if (debugName.empty())
			{
				debugName = physical.textureResourceDesc.bAllowDepthStencil ? L"FG_DepthTransient" : L"FG_ColorTransient";
			}
			allocation.ownedResource = resources.CreateAliasingTextureResource(memoryBlock, 0, desc, debugName);
			break;
		}
		case FrameGraphResourceKind::Buffer:
		{
			const RhiTransientBufferAllocationDesc desc{.ResourceDesc = physical.bufferResourceDesc, .InitialState = physical.initialState};
			if (debugName.empty())
			{
				debugName = L"FG_BufferTransient";
			}
			allocation.ownedResource = resources.CreateAliasingBufferResource(memoryBlock, 0, desc, debugName);
			break;
		}
		default:
			Diagnostics::Fatal(LogFrameGraphTransientAllocator, __FILE__, __LINE__, "FrameGraphTransientAllocator: unsupported transient resource kind for heap-backed allocation");
			break;
	}

	allocation.Access.resource = resources.GetResourceHandle(allocation.ownedResource);
	allocation.Access.EnsureViews(metadata, allocation.Plan.views, m_renderHardwareInterface.GetDescriptorService());
}
