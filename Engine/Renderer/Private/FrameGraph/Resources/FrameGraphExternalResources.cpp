#include "PCH.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

#include <format>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameGraphExternalLogger, "Renderer.FrameGraph");

static std::string FormatResourceName(const FrameGraphResourceMetadata& metadata)
{
	return metadata.debugName.empty() ? std::format("handle {}", metadata.handle.index) : metadata.debugName;
}

static void FailMissingUnorderedAccessSupport(const FrameGraphResourceMetadata& metadata) noexcept
{
	const std::string message = std::format(
		"FrameGraph external resource validation failed: resource='{}' handle={} ownership={} requiredUsage=UnorderedAccess "
		"remediation='create/import the resource with unordered-access support or remove UAV declarations for this pass path'",
		FormatResourceName(metadata),
		metadata.handle.index,
		IsExternalFrameGraphResource(metadata.ownership) ? "External" : "Internal");

	Diagnostics::Fatal(g_frameGraphExternalLogger, __FILE__, __LINE__, message);
}

void FrameGraph::SyncImportedResourceViews(const FrameGraphResourceRegistry::Entry& entry, FrameGraphResourceViewRequirements requirements) const noexcept
{
	const FrameGraphResourceMetadata& metadata = entry.metadata;
	if (metadata.kind == FrameGraphResourceKind::BackBuffer || metadata.kind == FrameGraphResourceKind::AccelerationStructure)
	{
		return;
	}

	FrameGraphResourceAccess& access = entry.access;
	if (!access.IsResolved())
	{
		return;
	}

	requirements.bRenderTarget &= metadata.kind == FrameGraphResourceKind::ColorRenderTarget;
	requirements.bUnorderedAccess &= metadata.kind != FrameGraphResourceKind::DepthStencil;
	const auto& resources = m_renderHardwareInterface.GetResourceService();
	if (requirements.bUnorderedAccess && !resources.SupportsUnorderedAccess(access.resource))
	{
		FailMissingUnorderedAccessSupport(metadata);
	}

	access.EnsureViews(metadata, requirements, m_renderHardwareInterface.GetDescriptorService());
}

void FrameGraph::ReleaseExternalResourceViews() noexcept
{
	for (const FrameGraphResourceRegistry::Entry& entry : m_resourceRegistry.GetResources())
	{
		const FrameGraphResourceMetadata& metadata = entry.metadata;
		if (!IsExternalFrameGraphResource(metadata.ownership) || metadata.kind == FrameGraphResourceKind::BackBuffer)
		{
			continue;
		}

		entry.access.ReleaseViews(m_renderHardwareInterface.GetDescriptorService());
	}
}

void FrameGraph::ReleaseExternalResourceViews(FrameGraphResourceHandle handle) noexcept
{
	if (!m_resourceRegistry.IsRegistered(handle))
	{
		return;
	}

	m_resourceRegistry.GetResource(handle).access.ReleaseViews(m_renderHardwareInterface.GetDescriptorService());
}
