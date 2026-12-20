#include "FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <string>

bool FrameGraphTransientAllocator::RequiresUnorderedAccessView(const FrameGraphTransientResourcePlan& transientPlan) noexcept
{
	return transientPlan.kind != FrameGraphResourceKind::DepthStencil && transientPlan.lifetime.bRequiresUnorderedAccessView;
}

static std::wstring BuildWideDebugName(const std::string& name, const wchar_t* defaultDebugName)
{
	if (name.empty())
	{
		return defaultDebugName;
	}

	return std::wstring(name.begin(), name.end());
}

void FrameGraphTransientAllocator::CreateTextureAllocation(AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, RhiOwnedMemoryBlockHandle memoryBlock)
{
	const bool bDepthStencil = transientPlan.kind == FrameGraphResourceKind::DepthStencil;
	const auto& allocationPlan = transientPlan.physicalAllocation;
	const auto& texture = allocationPlan.textureResourceDesc;
	const std::wstring debugName = BuildWideDebugName(transientPlan.debugName, bDepthStencil ? L"FG_DepthTransient" : L"FG_ColorTransient");

	const RhiTransientTextureAllocationDesc allocationDesc{
		.ResourceDesc = texture,
		.ClearValue = allocationPlan.bHasOptimizedClearValue ? allocationPlan.optimizedClearValue : RhiOptimizedClearValue{},
		.InitialState = allocationPlan.initialState
	};

	auto& resourceService = m_renderHardwareInterface.GetResourceService();
	allocation.ownedResource = resourceService.CreateAliasingTextureResource(memoryBlock, allocationPlan.memoryBlockOffset, allocationDesc, debugName);
}

void FrameGraphTransientAllocator::CreateBufferAllocation(AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, RhiOwnedMemoryBlockHandle memoryBlock)
{
	const std::wstring debugName = BuildWideDebugName(transientPlan.debugName, L"FG_BufferTransient");
	const auto& allocationPlan = transientPlan.physicalAllocation;
	const RhiTransientBufferAllocationDesc allocationDesc{.ResourceDesc = allocationPlan.bufferResourceDesc, .InitialState = allocationPlan.initialState};

	allocation.ownedResource = m_renderHardwareInterface.GetResourceService().CreateAliasingBufferResource(memoryBlock, allocationPlan.memoryBlockOffset, allocationDesc, debugName);
}
