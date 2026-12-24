#include "PCH.h"
#include "FrameGraph/FrameGraph.h"

#include "RHI/Public/Config/DepthConvention.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <format>

std::vector<FrameGraph::DeclaredResourceUse> FrameGraph::CollectDeclaredResourceUse() const
{
	std::vector<DeclaredResourceUse> resourceUses(m_resourceRegistry.GetResources().size());
	for (const FrameGraphPassNode& passRecord : m_compiledPlan.passes)
	{
		for (const PassResourceDeclaration& declaration : passRecord.declarations)
		{
			DeclaredResourceUse& use = resourceUses[declaration.handle.index];
			use.Views.bRenderTarget |= declaration.usage == ResourceUsage::RenderTarget;
			use.Views.bShaderRead |= declaration.usage == ResourceUsage::ShaderRead;
			use.Views.bUnorderedAccess |= declaration.usage == ResourceUsage::UnorderedAccess;
			use.bUsed = true;
			use.bWritten |= WritesToUsage(declaration.usage);
			use.bDepthWrite |= declaration.usage == ResourceUsage::DepthWrite;
		}
	}
	for (const FrameGraphResourceHandle texture : m_compiledPlan.exportedTextures)
	{
		resourceUses[texture.index].Views.bShaderRead = true;
	}
	return resourceUses;
}

static void DescribeTransientBuffer(const FrameGraphBufferDesc& desc, FrameGraphTransientAllocation& allocation)
{
	allocation.pool = RhiTransientAllocationPool::Buffer;
	allocation.bufferResourceDesc = {.SizeInBytes = desc.sizeInBytes, .StrideInBytes = desc.strideInBytes, .bAllowUnorderedAccess = allocation.views.bUnorderedAccess};
}

static void DescribeTransientTexture(const FrameGraphTextureDesc& desc, FrameGraphTransientAllocation& allocation)
{
	const bool bDepthStencil = desc.kind == FrameGraphTextureKind::DepthStencil;
	allocation.textureResourceDesc = {
		.Width = desc.width,
		.Height = desc.height,
		.Format = desc.format,
		.MipLevels = 1,
		.SampleCount = desc.sampleCount,
		.bAllowRenderTarget = allocation.views.bRenderTarget,
		.bAllowDepthStencil = bDepthStencil,
		.bAllowUnorderedAccess = allocation.views.bUnorderedAccess
	};
	if (bDepthStencil)
	{
		allocation.pool = RhiTransientAllocationPool::DepthStencilTexture;
		allocation.optimizedClearValue = {.ValueType = RhiOptimizedClearValue::Type::DepthStencil, .Format = desc.format, .Depth = DepthConvention::ClearDepth, .Stencil = 0};
	}
	else if (allocation.views.bRenderTarget)
	{
		allocation.pool = RhiTransientAllocationPool::RenderTargetTexture;
		allocation.optimizedClearValue = {.ValueType = RhiOptimizedClearValue::Type::Color, .Format = desc.format, .Color = desc.clearColor};
	}
}

static FrameGraphTransientAllocation DescribeTransientAllocation(const FrameGraphResourceMetadata& metadata, FrameGraphResourceViewRequirements views, const RhiResourceService& resources)
{
	FrameGraphTransientAllocation allocation{.handle = metadata.handle, .initialState = metadata.initialState, .views = views};
	RhiResourceAllocationInfo info;
	if (metadata.kind == FrameGraphResourceKind::Buffer)
	{
		DescribeTransientBuffer(metadata.bufferDesc, allocation);
		info = resources.GetBufferAllocationInfo(allocation.bufferResourceDesc);
	}
	else
	{
		DescribeTransientTexture(metadata.textureDesc, allocation);
		info = resources.GetTextureAllocationInfo(allocation.textureResourceDesc);
	}
	allocation.sizeInBytes = info.SizeInBytes;
	allocation.alignment = info.Alignment;
	return allocation;
}

static void EnsureImportedViews(const FrameGraphResourceRegistry::Entry& entry, FrameGraphResourceViewRequirements views, RenderHardwareInterface& renderHardwareInterface)
{
	if (views.bUnorderedAccess && !renderHardwareInterface.GetResourceService().SupportsUnorderedAccess(entry.access.resource))
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "Renderer.FrameGraph");
		const auto message = std::format("Frame graph pass writes imported resource '{}', which was created without unordered-access support.", entry.metadata.debugName);
		Diagnostics::Fatal(logger, __FILE__, __LINE__, message);
	}
	entry.access.EnsureViews(entry.metadata, views, renderHardwareInterface.GetDescriptorService());
}

void FrameGraph::PrepareGraphResources()
{
	const auto resourceUses = CollectDeclaredResourceUse();
	PrepareTextureHistories(resourceUses);

	for (const FrameGraphResourceRegistry::Entry& entry : m_resourceRegistry.GetResources())
	{
		const FrameGraphResourceViewRequirements views = resourceUses[entry.metadata.handle.index].Views;
		if (entry.metadata.ownership == FrameGraphResourceOwnership::Transient)
		{
			m_compiledPlan.transients.push_back({.allocation = DescribeTransientAllocation(entry.metadata, views, m_renderHardwareInterface.GetResourceService())});
		}
		else if (entry.access.resource)
		{
			// Back buffers have no graph-owned resource; presentation supplies their views.
			EnsureImportedViews(entry, views, m_renderHardwareInterface);
		}
	}
}
