// Gives every resource the frame uses a GPU object: pooled resources for what the frame created, views for what it registered.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Resources/TransientResourcePool.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"
#include "View/DepthConvention.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameGraphAllocationLogger, "Renderer.FrameGraph");

std::vector<FrameGraphResourceViewRequirements> FrameGraph::CollectViewRequirements() const
{
	std::vector<FrameGraphResourceViewRequirements> views(m_resources.size());
	for (const FrameGraphPass& pass : m_plan.Passes)
	{
		for (const PassResourceDeclaration& declaration : pass.Declarations)
		{
			FrameGraphResourceViewRequirements& required = views[declaration.Handle.Index];
			required.bRenderTarget |= declaration.Usage == ResourceUsage::RenderTarget;
			required.bShaderRead |= declaration.Usage == ResourceUsage::ShaderRead;
			required.bUnorderedAccess |= declaration.Usage == ResourceUsage::UnorderedAccess;
		}
	}

	// Whoever receives an extracted texture reads it.
	for (std::size_t index = 0; index < m_resources.size(); ++index)
	{
		views[index].bShaderRead |= m_resources[index].ExtractionTarget != nullptr;
	}

	return views;
}

static PooledResourceDesc DescribePooledTexture(const FrameGraphTextureDesc& desc, FrameGraphResourceViewRequirements views) noexcept
{
	PooledResourceDesc pooled{
		.Texture = {
			.Width = desc.Extent.Width,
			.Height = desc.Extent.Height,
			.Format = desc.Format,
			.MipLevels = 1,
			.bAllowRenderTarget = views.bRenderTarget,
			.bAllowDepthStencil = desc.bDepthStencil,
			.bAllowUnorderedAccess = views.bUnorderedAccess}};
	if (desc.bDepthStencil)
	{
		pooled.Texture.ClearValue = {.ValueType = RhiClearValueType::DepthStencil, .Format = desc.Format, .Depth = DepthConvention::ClearDepth};
	}
	else if (views.bRenderTarget)
	{
		pooled.Texture.ClearValue = {.ValueType = RhiClearValueType::Color, .Format = desc.Format, .Color = desc.ClearColor};
	}

	return pooled;
}

static PooledResourceDesc DescribePooledResource(const FrameGraphResource& resource, FrameGraphResourceViewRequirements views) noexcept
{
	const bool bIsBuffer = resource.Kind == FrameGraphResourceKind::Buffer;
	if (bIsBuffer)
	{
		const FrameGraphBufferDesc& desc = resource.BufferDesc;
		PooledResourceDesc describePooledResource = {.Buffer = {.SizeInBytes = desc.SizeInBytes, .StrideInBytes = desc.StrideInBytes, .bAllowUnorderedAccess = views.bUnorderedAccess}};
		return describePooledResource;
	}

	auto resolvedDescribePooledResource = DescribePooledTexture(resource.TextureDesc, views);
	return resolvedDescribePooledResource;
}

// Walks the passes in execution order: a resource is taken from the pool before its first pass and given back after its last,
// so transients with the same description and disjoint lifetimes share one GPU object.
void FrameGraph::AllocateTransientResources(std::span<const FrameGraphResourceViewRequirements> views)
{
	std::vector<FrameGraphPassIndex> lastPasses(m_resources.size());
	for (FrameGraphPassIndex passIndex = 0; passIndex < m_plan.Passes.size(); ++passIndex)
	{
		for (const PassResourceDeclaration& declaration : m_plan.Passes[passIndex].Declarations)
		{
			lastPasses[declaration.Handle.Index] = passIndex;
		}
	}

	for (FrameGraphPassIndex passIndex = 0; passIndex < m_plan.Passes.size(); ++passIndex)
	{
		for (const PassResourceDeclaration& declaration : m_plan.Passes[passIndex].Declarations)
		{
			FrameGraphResource& resource = m_resources[declaration.Handle.Index];
			const bool bMissingAllocation = !resource.bExternal && resource.Pooled == nullptr;
			if (bMissingAllocation)
			{
				AcquirePooledResource(resource, views[declaration.Handle.Index]);
			}
		}

		for (const PassResourceDeclaration& declaration : m_plan.Passes[passIndex].Declarations)
		{
			FrameGraphResource& resource = m_resources[declaration.Handle.Index];
			const bool bKeptAfterFrame = resource.bExternal || resource.ExtractionTarget != nullptr;
			const bool bReleaseResource = !bKeptAfterFrame && lastPasses[declaration.Handle.Index] == passIndex;
			if (bReleaseResource)
			{
				resource.PoolReference.reset();
			}
		}
	}
}

void FrameGraph::AcquirePooledResource(FrameGraphResource& resource, FrameGraphResourceViewRequirements views)
{
	const PooledResourceDesc desc = DescribePooledResource(resource, views);
	resource.PoolReference = m_transientResourcePool.Acquire(desc, resource.DebugName);
	resource.Pooled = resource.PoolReference.get();
	resource.InitialState = resource.Pooled->GetState();
	resource.Access = resource.Pooled->EnsureViews(views);
}

static void RequireUsageSupport(bool bSupported, const FrameGraphResource& resource, const char* usage)
{
	if (!bSupported)
	{
		const auto message = std::format("Frame graph pass uses registered resource '{}' as {}, which it was created without support for.", resource.DebugName, usage);
		Diagnostics::Fatal(g_frameGraphAllocationLogger, __FILE__, __LINE__, message);
	}
}

void FrameGraph::EnsureExternalViews(FrameGraphResource& resource, FrameGraphResourceViewRequirements required)
{
	const bool bHasPooled = resource.Pooled != nullptr;
	if (bHasPooled)
	{
		const RhiTextureResourceDesc& stored = resource.Pooled->GetDesc().Texture;
		RequireUsageSupport(!required.bUnorderedAccess || stored.bAllowUnorderedAccess, resource, "an unordered-access target");
		RequireUsageSupport(!required.bRenderTarget || stored.bAllowRenderTarget, resource, "a render target");
		resource.Access = resource.Pooled->EnsureViews(required);
		return;
	}

	const bool bWritable = !required.bUnorderedAccess || m_dynamicRhi.GetResourceAllocator().SupportsUnorderedAccess(resource.Access.Resource);
	RequireUsageSupport(bWritable, resource, "an unordered-access target");

	RhiDescriptorAllocator& descriptors = m_dynamicRhi.GetDescriptorAllocator();
	const bool bIsBuffer = resource.Kind == FrameGraphResourceKind::Buffer;
	if (bIsBuffer)
	{
		resource.Access.EnsureBufferViews(resource.BufferDesc.SizeInBytes, resource.BufferDesc.StrideInBytes, required, descriptors);
	}
	else
	{
		resource.Access.EnsureTextureViews(resource.TextureDesc.Format, resource.TextureDesc.bDepthStencil, required, descriptors);
	}
}
