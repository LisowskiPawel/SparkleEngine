#include "FrameGraph/Resources/FrameGraphTransientAllocator.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <algorithm>
#include <string>

bool FrameGraphTransientAllocator::RequiresShaderResourceView(const FrameGraphTransientResourcePlan& transientPlan) noexcept
{
	return std::find(transientPlan.lifetime.requiredStates.begin(), transientPlan.lifetime.requiredStates.end(), ResourceState::ShaderResource) != transientPlan.lifetime.requiredStates.end();
}

bool FrameGraphTransientAllocator::RequiresUnorderedAccessView(const FrameGraphTransientResourcePlan& transientPlan) noexcept
{
	return transientPlan.kind != FrameGraphResourceKind::DepthStencil
		&& std::find(transientPlan.lifetime.requiredStates.begin(), transientPlan.lifetime.requiredStates.end(), ResourceState::UnorderedAccess) != transientPlan.lifetime.requiredStates.end();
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
	FrameGraphResourceAccess& access = allocation.Access;
	access.resource = resourceService.GetResourceHandle(allocation.ownedResource);

	auto& descriptors = m_renderHardwareInterface.GetDescriptorService();
	if (bDepthStencil)
	{
		const auto view = RhiResourceViewDesc::DepthStencil(access.resource, texture.Format);
		access.depthStencilView = descriptors.CreateResourceView(view);
	}
	else if (texture.bAllowRenderTarget)
	{
		const auto view = RhiResourceViewDesc::RenderTarget(access.resource, texture.Format);
		access.renderTargetView = descriptors.CreateResourceView(view);
	}

	if (RequiresShaderResourceView(transientPlan))
	{
		const auto view = RhiResourceViewDesc::TextureShaderResource(access.resource, texture.Format);
		access.shaderResourceView = descriptors.CreateResourceView(view);
	}
	if (RequiresUnorderedAccessView(transientPlan))
	{
		const auto view = RhiResourceViewDesc::TextureUnorderedAccess(access.resource, texture.Format);
		access.unorderedAccessView = descriptors.CreateResourceView(view);
	}
}

void FrameGraphTransientAllocator::CreateBufferAllocation(AllocationRecord& allocation, const FrameGraphTransientResourcePlan& transientPlan, RhiOwnedMemoryBlockHandle memoryBlock)
{
	const std::wstring debugName = BuildWideDebugName(transientPlan.debugName, L"FG_BufferTransient");
	const auto& allocationPlan = transientPlan.physicalAllocation;
	const RhiTransientBufferAllocationDesc allocationDesc{.ResourceDesc = allocationPlan.bufferResourceDesc, .InitialState = allocationPlan.initialState};

	allocation.ownedResource = m_renderHardwareInterface.GetResourceService().CreateAliasingBufferResource(memoryBlock, allocationPlan.memoryBlockOffset, allocationDesc, debugName);

	allocation.Access.resource = m_renderHardwareInterface.GetResourceService().GetResourceHandle(allocation.ownedResource);

	if (RequiresShaderResourceView(transientPlan))
	{
		const RhiResourceViewDesc shaderResourceViewDesc = RhiResourceViewDesc::BufferShaderResource(
			allocation.Access.resource,
			allocationPlan.bufferResourceDesc.SizeInBytes,
			allocationPlan.bufferResourceDesc.StrideInBytes);

		allocation.Access.shaderResourceView = m_renderHardwareInterface.GetDescriptorService().CreateResourceView(shaderResourceViewDesc);
	}

	if (RequiresUnorderedAccessView(transientPlan))
	{
		const RhiResourceViewDesc unorderedAccessViewDesc = RhiResourceViewDesc::BufferUnorderedAccess(
			allocation.Access.resource,
			allocationPlan.bufferResourceDesc.SizeInBytes,
			allocationPlan.bufferResourceDesc.StrideInBytes);

		allocation.Access.unorderedAccessView = m_renderHardwareInterface.GetDescriptorService().CreateResourceView(unorderedAccessViewDesc);
	}
}
