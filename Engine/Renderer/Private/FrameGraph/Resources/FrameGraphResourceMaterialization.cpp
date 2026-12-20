#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "Renderer/Private/FrameGraph/Resources/FrameGraphTransientAllocator.h"

#include "Config/DepthConvention.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <vector>

static std::vector<FrameGraphResourceViewRequirements> CollectDeclaredViewRequirements(const FrameGraphPlan& plan, std::size_t resourceCount)
{
	std::vector<FrameGraphResourceViewRequirements> requirements(resourceCount);
	for (const FrameGraphPassNode& passRecord : plan.passes)
	{
		for (const PassResourceDeclaration& declaration : passRecord.declarations)
		{
			if (declaration.handle.index < requirements.size())
			{
				FrameGraphResourceViewRequirements& views = requirements[declaration.handle.index];
				views.bRenderTarget |= declaration.usage == ResourceUsage::RenderTarget;
				views.bShaderRead |= declaration.usage == ResourceUsage::ShaderRead;
				views.bUnorderedAccess |= UsesUnorderedAccess(declaration.usage);
			}
		}
	}
	return requirements;
}

static RhiBufferResourceDesc BuildTransientBufferDesc(const FrameGraphBufferDesc& desc, bool bRequiresUnorderedAccess) noexcept
{
	return RhiBufferResourceDesc{.SizeInBytes = desc.sizeInBytes, .StrideInBytes = desc.strideInBytes, .bAllowUnorderedAccess = bRequiresUnorderedAccess};
}

static RhiTextureResourceDesc BuildTransientResourceDesc(const FrameGraphTextureDesc& desc, FrameGraphResourceKind kind, bool bRequiresRenderTarget, bool bRequiresUnorderedAccess) noexcept
{
	RhiTextureResourceDesc resourceDesc{};
	resourceDesc.Width = desc.width;
	resourceDesc.Height = desc.height;
	resourceDesc.Format = desc.format;
	resourceDesc.MipLevels = 1;
	resourceDesc.SampleCount = desc.sampleCount;
	resourceDesc.bAllowRenderTarget = kind == FrameGraphResourceKind::ColorRenderTarget && bRequiresRenderTarget;
	resourceDesc.bAllowDepthStencil = kind == FrameGraphResourceKind::DepthStencil;
	resourceDesc.bAllowUnorderedAccess = bRequiresUnorderedAccess;
	return resourceDesc;
}

static RhiOptimizedClearValue BuildTransientOptimizedClearValue(const FrameGraphTextureDesc& desc, FrameGraphResourceKind kind) noexcept
{
	RhiOptimizedClearValue clearValue{};
	clearValue.Format = desc.format;

	if (kind == FrameGraphResourceKind::DepthStencil)
	{
		clearValue.ValueType = RhiOptimizedClearValue::Type::DepthStencil;
		clearValue.Depth = DepthConvention::GetClearDepth();
		clearValue.Stencil = 0;
		return clearValue;
	}

	clearValue.ValueType = RhiOptimizedClearValue::Type::Color;
	clearValue.Color = desc.clearColor;
	return clearValue;
}

static RhiTransientAllocationPool ResolveTransientAllocationPool(FrameGraphResourceKind kind, bool bRequiresRenderTarget) noexcept
{
	if (kind == FrameGraphResourceKind::DepthStencil)
	{
		return RhiTransientAllocationPool::DepthStencilTexture;
	}

	if (kind == FrameGraphResourceKind::Buffer)
	{
		return RhiTransientAllocationPool::Buffer;
	}

	return bRequiresRenderTarget ? RhiTransientAllocationPool::RenderTargetTexture : RhiTransientAllocationPool::Texture;
}

static FrameGraphTransientResourcePlan BuildTransientResourcePlan(
    const FrameGraphResourceMetadata& resourceMetadata,
    FrameGraphResourceViewRequirements views,
    const RhiResourceService& resources) noexcept
{
	const bool bIsBuffer = resourceMetadata.kind == FrameGraphResourceKind::Buffer;
	const bool bHasClearValueRenderTarget = resourceMetadata.kind == FrameGraphResourceKind::DepthStencil || views.bRenderTarget;
	const bool bHasOptimizedClearValue = !bIsBuffer && bHasClearValueRenderTarget;

	const RhiBufferResourceDesc bufferResourceDesc = bIsBuffer ? BuildTransientBufferDesc(resourceMetadata.bufferDesc, views.bUnorderedAccess) : RhiBufferResourceDesc{};

	const RhiTextureResourceDesc textureResourceDesc = bIsBuffer ? RhiTextureResourceDesc{}
	                                                             : BuildTransientResourceDesc(resourceMetadata.textureDesc, resourceMetadata.kind, views.bRenderTarget, views.bUnorderedAccess);

	const RhiResourceAllocationInfo allocationInfo = bIsBuffer ? resources.GetBufferAllocationInfo(bufferResourceDesc) : resources.GetTextureAllocationInfo(textureResourceDesc);

	const RhiOptimizedClearValue clearValue = bHasOptimizedClearValue ? BuildTransientOptimizedClearValue(resourceMetadata.textureDesc, resourceMetadata.kind) : RhiOptimizedClearValue{};

	return FrameGraphTransientResourcePlan{
	    .handle = resourceMetadata.handle,
	    .debugName = resourceMetadata.debugName,
	    .kind = resourceMetadata.kind,
	    .physicalAllocation = FrameGraphTransientResourcePlan::PhysicalAllocationPlan{
	        .physicalBlockIndex = INVALID_FRAME_GRAPH_RESOURCE_INDEX,
	        .pool = ResolveTransientAllocationPool(resourceMetadata.kind, views.bRenderTarget),
	        .sizeInBytes = allocationInfo.SizeInBytes,
	        .alignment = allocationInfo.Alignment,
	        .memoryBlockOffset = 0,
	        .textureResourceDesc = textureResourceDesc,
	        .bufferResourceDesc = bufferResourceDesc,
	        .optimizedClearValue = clearValue,
	        .bHasOptimizedClearValue = bHasOptimizedClearValue,
	        .initialState = resourceMetadata.initialState}};
}

void FrameGraph::BuildResourceMaterializationPlan(FrameGraphPlan& plan) const noexcept
{
	plan.transients.resources.clear();
	const auto& registered = m_resourceRegistry.GetResources();
	const std::vector<FrameGraphResourceViewRequirements> requirements = CollectDeclaredViewRequirements(plan, registered.size());
	const RhiResourceService& resources = m_renderHardwareInterface.GetResourceService();

	for (const FrameGraphResourceMetadata& metadata : registered)
	{
		const FrameGraphResourceViewRequirements views = requirements[metadata.handle.index];
		if (metadata.ownership == FrameGraphResourceOwnership::Transient)
		{
			plan.transients.resources.push_back(BuildTransientResourcePlan(metadata, views, resources));
		}
		else if (IsExternalFrameGraphResource(metadata.ownership))
		{
			SyncImportedResourceViews(metadata, views);
		}
	}
}

void FrameGraph::PrepareTransientAllocations(const FrameGraphTransientPlan& plan) noexcept
{
	if (!m_transientAllocator->Prepare(plan))
	{
		return;
	}

	// Barrier planning must use the initial states of replacement GPU resources.
	for (const FrameGraphTransientResourcePlan& transient : plan.resources)
	{
		m_resourceStateTracker.UpdateCurrentState(transient.handle, transient.physicalAllocation.initialState);
	}
}

void FrameGraph::EnsureTransientResourcesMaterialized(const FrameGraphPlan& plan) const noexcept
{
	for (const FrameGraphTransientResourcePlan& transientPlan : plan.transients.resources)
	{
		const FrameGraphResourceMetadata& metadata = m_resourceRegistry.GetMetadata(transientPlan.handle);
		const FrameGraphResourceAccess& access = m_transientAllocator->Materialize(transientPlan, metadata);
		m_resourceResolver.SetResolvedAccess(transientPlan.handle, access);
	}
}
