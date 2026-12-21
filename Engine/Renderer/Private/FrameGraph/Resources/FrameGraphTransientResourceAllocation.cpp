#include "FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "FrameGraph/FrameGraphResourceTypes.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <string>

bool FrameGraphTransientAllocator::RequiresUnorderedAccessView(const FrameGraphTransientResourcePlan& transientPlan) noexcept
{
	return !transientPlan.physicalAllocation.textureResourceDesc.bAllowDepthStencil && transientPlan.lifetime.bRequiresUnorderedAccessView;
}

static std::wstring BuildWideDebugName(const std::string& name, const wchar_t* defaultDebugName)
{
	if (name.empty())
	{
		return defaultDebugName;
	}

	return std::wstring(name.begin(), name.end());
}

void FrameGraphTransientAllocator::CreateTextureAllocation(
	AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata, RhiOwnedMemoryBlockHandle memoryBlock)
{
	const auto& allocationPlan = transientPlan.physicalAllocation;
	const auto& texture = allocationPlan.textureResourceDesc;
	const std::wstring debugName = BuildWideDebugName(metadata.debugName, texture.bAllowDepthStencil ? L"FG_DepthTransient" : L"FG_ColorTransient");

	const RhiTransientTextureAllocationDesc allocationDesc{
		.ResourceDesc = texture,
		.ClearValue = allocationPlan.optimizedClearValue,
		.InitialState = allocationPlan.initialState
	};

	auto& resourceService = m_renderHardwareInterface.GetResourceService();
	allocation.ownedResource = resourceService.CreateAliasingTextureResource(memoryBlock, 0, allocationDesc, debugName);
}

void FrameGraphTransientAllocator::CreateBufferAllocation(
	AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, const FrameGraphResourceMetadata& metadata, RhiOwnedMemoryBlockHandle memoryBlock)
{
	const std::wstring debugName = BuildWideDebugName(metadata.debugName, L"FG_BufferTransient");
	const auto& allocationPlan = transientPlan.physicalAllocation;
	const RhiTransientBufferAllocationDesc allocationDesc{.ResourceDesc = allocationPlan.bufferResourceDesc, .InitialState = allocationPlan.initialState};

	allocation.ownedResource = m_renderHardwareInterface.GetResourceService().CreateAliasingBufferResource(memoryBlock, 0, allocationDesc, debugName);
}
