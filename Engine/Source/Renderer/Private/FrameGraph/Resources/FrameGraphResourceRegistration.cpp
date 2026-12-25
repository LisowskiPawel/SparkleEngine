#include "PCH.h"
#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <cassert>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameGraphResourceLogger, "Renderer.FrameGraph");

static FrameGraphResourceKind ResolveTextureResourceKind(FrameGraphTextureKind kind) noexcept
{
	return kind == FrameGraphTextureKind::DepthStencil ? FrameGraphResourceKind::DepthStencil : FrameGraphResourceKind::ColorRenderTarget;
}

FrameGraphTextureHandle FrameGraph::ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState)
{
	return {m_resourceRegistry.RegisterTexture(desc, FrameGraphResourceKind::BackBuffer, FrameGraphResourceOwnership::External, initialState)};
}

FrameGraphTextureHandle FrameGraph::CreateTexture(const FrameGraphTextureDesc& desc)
{
	const auto resourceKind = ResolveTextureResourceKind(desc.kind);
	return {m_resourceRegistry.RegisterTexture(desc, resourceKind, FrameGraphResourceOwnership::Transient, ResourceState::Undefined)};
}

FrameGraphBufferHandle FrameGraph::CreateBuffer(const FrameGraphBufferDesc& desc)
{
	return {m_resourceRegistry.RegisterBuffer(desc, FrameGraphResourceOwnership::Transient, ResourceState::Common)};
}

void FrameGraph::ReleaseResourceViews(FrameGraphResourceHandle handle) const noexcept
{
	m_resourceRegistry.GetResource(handle).access.ReleaseViews(m_renderHardwareInterface.GetDescriptorService());
}

void FrameGraph::BindImportedResource(const FrameGraphResourceRegistry::Entry& entry, RhiResourceHandle resource, ResourceState state) const
{
	if (!resource)
	{
		const auto message = std::format("Frame graph resource '{}' was imported in state {} without a native resource.", entry.metadata.debugName, ResourceStateToString(state));
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}
	if (entry.access.resource.Value != resource.Value)
	{
		ReleaseResourceViews(entry.metadata.handle);
		entry.access.resource = resource;
	}
	entry.runtimeState = state;
}

FrameGraphAccelerationStructureHandle FrameGraph::ImportAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource)
{
	constexpr auto state = ResourceState::RayTracingAccelerationStructure;
	const auto handle = m_resourceRegistry.RegisterPersistentAccelerationStructure(name, state);
	BindImportedResource(m_resourceRegistry.GetResource(handle), m_renderHardwareInterface.GetResourceService().GetResourceHandle(resource), state);
	return {handle};
}

FrameGraphTextureHandle FrameGraph::ImportTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, ResourceState state)
{
	if (!shaderResourceView)
	{
		const auto message = std::format("Imported frame-graph texture '{}' has no shader resource view.", desc.name);
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}

	const auto resourceKind = ResolveTextureResourceKind(desc.kind);
	const auto handle = m_resourceRegistry.RegisterTexture(desc, resourceKind, FrameGraphResourceOwnership::External, state);
	FrameGraphTextureDesc& registered = m_resourceRegistry.GetMetadata(handle).textureDesc;
	if (registered != desc)
	{
		ReleaseResourceViews(handle);
		registered = desc;
	}
	const auto& entry = m_resourceRegistry.GetResource(handle);
	BindImportedResource(entry, m_renderHardwareInterface.GetResourceService().GetResourceHandle(resource), state);

	auto& access = entry.access;
	if (access.shaderResourceView != shaderResourceView)
	{
		if (access.bOwnsShaderResourceView)
		{
			m_renderHardwareInterface.GetDescriptorService().ReleaseResourceView(access.shaderResourceView);
		}
		access.shaderResourceView = shaderResourceView;
		access.bOwnsShaderResourceView = false;
	}
	return {handle};
}

FrameGraphBufferHandle FrameGraph::ImportBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, ResourceState state)
{
	return ImportBuffer(desc, m_renderHardwareInterface.GetResourceService().GetResourceHandle(resource), state);
}

FrameGraphBufferHandle FrameGraph::ImportBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, ResourceState state)
{
	const auto handle = m_resourceRegistry.RegisterBuffer(desc, FrameGraphResourceOwnership::External, state);
	FrameGraphBufferDesc& registered = m_resourceRegistry.GetMetadata(handle).bufferDesc;
	if (registered != desc)
	{
		ReleaseResourceViews(handle);
		registered = desc;
	}
	BindImportedResource(m_resourceRegistry.GetResource(handle), resource, state);
	return {handle};
}

RhiGpuDescriptorHandle FrameGraph::ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept
{
	const auto& access = m_resourceRegistry.GetResource(handle).access;
	assert(access.shaderResourceView);
	return m_renderHardwareInterface.GetDescriptorService().GetResourceViewGpuHandle(access.shaderResourceView);
}

RhiResourceHandle FrameGraph::ResolveResource(FrameGraphResourceHandle handle) const noexcept
{
	const auto& entry = m_resourceRegistry.GetResource(handle);
	return entry.metadata.kind == FrameGraphResourceKind::BackBuffer ? m_renderHardwareInterface.GetPresentationService().GetBackBufferResource() : entry.access.resource;
}
