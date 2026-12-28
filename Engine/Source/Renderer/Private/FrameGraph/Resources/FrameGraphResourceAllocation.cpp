// Gives every resource the frame uses a GPU object: pooled resources for what the frame created, views for what it registered.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Resources/TransientResourcePool.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Resources/RhiResourceService.h"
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
			FrameGraphResourceViewRequirements& required = views[declaration.handle.index];
			required.bRenderTarget |= declaration.usage == ResourceUsage::RenderTarget;
			required.bShaderRead |= declaration.usage == ResourceUsage::ShaderRead;
			required.bUnorderedAccess |= declaration.usage == ResourceUsage::UnorderedAccess;
		}
	}
	// Whoever receives an extracted texture reads it.
	for (std::size_t index = 0; index < m_resources.size(); ++index)
	{
		views[index].bShaderRead |= m_resources[index].extractionTarget != nullptr;
	}
	return views;
}

static PooledResourceDesc DescribePooledTexture(const FrameGraphTextureDesc& desc, FrameGraphResourceViewRequirements views) noexcept
{
	PooledResourceDesc pooled{
		.Texture = {
			.Width = desc.extent.Width,
			.Height = desc.extent.Height,
			.Format = desc.format,
			.MipLevels = 1,
			.bAllowRenderTarget = views.bRenderTarget,
			.bAllowDepthStencil = desc.bDepthStencil,
			.bAllowUnorderedAccess = views.bUnorderedAccess}};
	if (desc.bDepthStencil)
	{
		pooled.Texture.ClearValue = {.ValueType = RhiClearValueType::DepthStencil, .Format = desc.format, .Depth = DepthConvention::ClearDepth};
	}
	else if (views.bRenderTarget)
	{
		pooled.Texture.ClearValue = {.ValueType = RhiClearValueType::Color, .Format = desc.format, .Color = desc.clearColor};
	}
	return pooled;
}

static PooledResourceDesc DescribePooledResource(const FrameGraphResource& resource, FrameGraphResourceViewRequirements views) noexcept
{
	if (resource.kind == FrameGraphResourceKind::Buffer)
	{
		const FrameGraphBufferDesc& desc = resource.bufferDesc;
		return {.Buffer = {.SizeInBytes = desc.sizeInBytes, .StrideInBytes = desc.strideInBytes, .bAllowUnorderedAccess = views.bUnorderedAccess}};
	}
	return DescribePooledTexture(resource.textureDesc, views);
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
			lastPasses[declaration.handle.index] = passIndex;
		}
	}

	for (FrameGraphPassIndex passIndex = 0; passIndex < m_plan.Passes.size(); ++passIndex)
	{
		for (const PassResourceDeclaration& declaration : m_plan.Passes[passIndex].Declarations)
		{
			FrameGraphResource& resource = m_resources[declaration.handle.index];
			if (!resource.bExternal && resource.pooled == nullptr)
			{
				AcquirePooledResource(resource, views[declaration.handle.index]);
			}
		}
		for (const PassResourceDeclaration& declaration : m_plan.Passes[passIndex].Declarations)
		{
			FrameGraphResource& resource = m_resources[declaration.handle.index];
			const bool bKeptAfterFrame = resource.bExternal || resource.extractionTarget != nullptr;
			if (!bKeptAfterFrame && lastPasses[declaration.handle.index] == passIndex)
			{
				resource.poolReference.reset();
			}
		}
	}
}

void FrameGraph::AcquirePooledResource(FrameGraphResource& resource, FrameGraphResourceViewRequirements views)
{
	const PooledResourceDesc desc = DescribePooledResource(resource, views);
	resource.poolReference = m_transientResourcePool.Acquire(desc, resource.debugName);
	resource.pooled = resource.poolReference.get();
	resource.initialState = resource.pooled->GetState();
	resource.access = resource.pooled->EnsureViews(views);
}

static void RequireUsageSupport(bool bSupported, const FrameGraphResource& resource, const char* usage)
{
	if (!bSupported)
	{
		const auto message = std::format("Frame graph pass uses registered resource '{}' as {}, which it was created without support for.", resource.debugName, usage);
		Diagnostics::Fatal(g_frameGraphAllocationLogger, __FILE__, __LINE__, message);
	}
}

void FrameGraph::EnsureExternalViews(FrameGraphResource& resource, FrameGraphResourceViewRequirements required)
{
	if (resource.pooled != nullptr)
	{
		const RhiTextureResourceDesc& stored = resource.pooled->GetDesc().Texture;
		RequireUsageSupport(!required.bUnorderedAccess || stored.bAllowUnorderedAccess, resource, "an unordered-access target");
		RequireUsageSupport(!required.bRenderTarget || stored.bAllowRenderTarget, resource, "a render target");
		resource.access = resource.pooled->EnsureViews(required);
		return;
	}

	const bool bWritable = !required.bUnorderedAccess || m_dynamicRhi.GetResourceService().SupportsUnorderedAccess(resource.access.resource);
	RequireUsageSupport(bWritable, resource, "an unordered-access target");
	RhiDescriptorService& descriptors = m_dynamicRhi.GetDescriptorService();
	if (resource.kind == FrameGraphResourceKind::Buffer)
	{
		resource.access.EnsureBufferViews(resource.bufferDesc.sizeInBytes, resource.bufferDesc.strideInBytes, required, descriptors);
	}
	else
	{
		resource.access.EnsureTextureViews(resource.textureDesc.format, resource.textureDesc.bDepthStencil, required, descriptors);
	}
}
