#include "PCH.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Window/Window.h"

#include <format>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameGraphResourceLogger, "Renderer.FrameGraph");

namespace
{
	FrameGraphTextureDesc ResolveTextureDesc(const FrameGraphTextureDesc& desc, const Window& window, std::string_view defaultName)
	{
		const std::uint32_t width = desc.width > 0 ? desc.width : static_cast<std::uint32_t>(window.GetWidth());
		const std::uint32_t height = desc.height > 0 ? desc.height : static_cast<std::uint32_t>(window.GetHeight());
		const std::string debugName = desc.name.empty() ? std::string{defaultName} : desc.name;
		return FrameGraphTextureDesc{debugName, width, height, desc.format, desc.kind, desc.sampleCount, desc.clearColor};
	}

	FrameGraphResourceKind ResolveTextureResourceKind(FrameGraphTextureKind kind) noexcept
	{
		return kind == FrameGraphTextureKind::DepthStencil ? FrameGraphResourceKind::DepthStencil : FrameGraphResourceKind::ColorRenderTarget;
	}

	FrameGraphBufferDesc ResolveBufferDesc(const FrameGraphBufferDesc& desc, std::string_view defaultName)
	{
		FrameGraphBufferDesc resolvedDesc = desc;
		if (resolvedDesc.name.empty())
		{
			resolvedDesc.name = std::string(defaultName);
		}

		return resolvedDesc;
	}

	std::string FormatResourceHandle(FrameGraphResourceHandle handle)
	{
		return handle.IsValid() ? std::format("{}", handle.index) : "invalid";
	}

}

FrameGraphTextureHandle FrameGraph::ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, "BackBuffer");
	const auto existing = FindResourceByName(resolvedDesc.name, FrameGraphResourceKind::BackBuffer, FrameGraphResourceOwnership::Imported);
	if (existing.IsValid())
	{
		return FrameGraphTextureHandle{existing};
	}
	const FrameGraphResourceHandle handle = AllocateDynamicResourceHandle();
	m_resourceRegistry.RegisterBackBuffer(handle, resolvedDesc, initialState);
	m_resourceStateTracker.RegisterResource(handle, initialState);
	m_resourceStateTracker.UpdateCurrentState(handle, initialState);
	m_resourceResolver.ClearResolvedAccess(handle);
	return FrameGraphTextureHandle{handle};
}

FrameGraphTextureHandle FrameGraph::ReservePersistentTexture(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, "PersistentTexture");
	const auto existing = FindResourceByName(resolvedDesc.name, ResolveTextureResourceKind(desc.kind), FrameGraphResourceOwnership::ExternalPersistent);
	if (existing.IsValid())
	{
		return FrameGraphTextureHandle{existing};
	}
	const FrameGraphResourceHandle handle = AllocateDynamicResourceHandle();
	m_resourceRegistry.RegisterPersistentTexture(handle, resolvedDesc, ResolveTextureResourceKind(desc.kind), initialState);
	m_resourceStateTracker.RegisterResource(handle, initialState);
	m_resourceStateTracker.UpdateCurrentState(handle, initialState);
	m_resourceResolver.ClearResolvedAccess(handle);
	return FrameGraphTextureHandle{handle};
}

FrameGraphTextureHandle FrameGraph::CreateTexture(const FrameGraphTextureDesc& desc) noexcept
{
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, "Texture");
	const FrameGraphResourceKind kind = ResolveTextureResourceKind(desc.kind);
	const auto existing = FindResourceByName(resolvedDesc.name, kind, FrameGraphResourceOwnership::Transient);
	if (existing.IsValid())
	{
		const auto& stored = m_resourceRegistry.GetMetadata(existing).textureDesc;

		assert(
		    stored.width == resolvedDesc.width && stored.height == resolvedDesc.height && stored.format == resolvedDesc.format && stored.sampleCount == resolvedDesc.sampleCount
		    && stored.clearColor == resolvedDesc.clearColor);

		return FrameGraphTextureHandle{existing};
	}
	const FrameGraphResourceHandle handle = AllocateDynamicResourceHandle();
	m_resourceRegistry.RegisterTransientTexture(handle, resolvedDesc, kind, ResourceState::Undefined);
	m_resourceStateTracker.RegisterResource(handle, ResourceState::Undefined);
	m_resourceResolver.ClearResolvedAccess(handle);
	return FrameGraphTextureHandle{handle};
}

FrameGraphBufferHandle FrameGraph::CreateBuffer(const FrameGraphBufferDesc& desc) noexcept
{
	const FrameGraphBufferDesc resolvedDesc = ResolveBufferDesc(desc, "Buffer");
	const auto existing = FindResourceByName(resolvedDesc.name, FrameGraphResourceKind::Buffer, FrameGraphResourceOwnership::Transient);
	if (existing.IsValid())
	{
		const auto& stored = m_resourceRegistry.GetMetadata(existing).bufferDesc;
		assert(stored.sizeInBytes == resolvedDesc.sizeInBytes && stored.strideInBytes == resolvedDesc.strideInBytes);
		return FrameGraphBufferHandle{existing};
	}
	const FrameGraphResourceHandle handle = AllocateDynamicResourceHandle();
	m_resourceRegistry.RegisterTransientBuffer(handle, resolvedDesc, ResourceState::Common);
	m_resourceStateTracker.RegisterResource(handle, ResourceState::Common);
	m_resourceResolver.ClearResolvedAccess(handle);
	return FrameGraphBufferHandle{handle};
}

FrameGraphBufferHandle FrameGraph::ReservePersistentBuffer(const FrameGraphBufferDesc& desc, ResourceState initialState) noexcept
{
	const FrameGraphBufferDesc resolvedDesc = ResolveBufferDesc(desc, "PersistentBuffer");
	const auto existing = FindResourceByName(resolvedDesc.name, FrameGraphResourceKind::Buffer, FrameGraphResourceOwnership::ExternalPersistent);
	if (existing.IsValid())
	{
		return FrameGraphBufferHandle{existing};
	}
	const FrameGraphResourceHandle handle = AllocateDynamicResourceHandle();
	m_resourceRegistry.RegisterPersistentBuffer(handle, resolvedDesc, initialState);
	m_resourceStateTracker.RegisterResource(handle, initialState);
	m_resourceStateTracker.UpdateCurrentState(handle, initialState);
	m_resourceResolver.ClearResolvedAccess(handle);
	return FrameGraphBufferHandle{handle};
}

FrameGraphAccelerationStructureHandle FrameGraph::ReservePersistentAccelerationStructure(std::string_view name, ResourceState initialState) noexcept
{
	const std::string resolvedName = std::string(name.empty() ? "PersistentAccelerationStructure" : name);
	const auto existing = FindResourceByName(resolvedName, FrameGraphResourceKind::AccelerationStructure, FrameGraphResourceOwnership::ExternalPersistent);
	if (existing.IsValid())
	{
		return FrameGraphAccelerationStructureHandle{existing};
	}
	const FrameGraphResourceHandle handle = AllocateDynamicResourceHandle();
	m_resourceRegistry.RegisterPersistentAccelerationStructure(handle, resolvedName, initialState);
	m_resourceStateTracker.RegisterResource(handle, initialState);
	m_resourceStateTracker.UpdateCurrentState(handle, initialState);
	m_resourceResolver.ClearResolvedAccess(handle);
	return FrameGraphAccelerationStructureHandle{handle};
}

void FrameGraph::FailPersistentBinding(FrameGraphResourceHandle handle, PersistentResourceType type, std::string_view name, ResourceState state, bool bHasResource) noexcept
{
	std::string_view resourceType;
	std::string_view operation;
	switch (type)
	{
		case PersistentResourceType::Buffer:
			resourceType = "persistent-buffer";
			operation = "BindPersistentBuffer";
			break;
		case PersistentResourceType::Texture:
			resourceType = "persistent-texture";
			operation = "BindPersistentTexture";
			break;
		case PersistentResourceType::AccelerationStructure:
			resourceType = "acceleration-structure";
			operation = "BindPersistentAccelerationStructure";
			break;
	}

	const std::string message = std::format(
	    "FrameGraph {} validation failed: operation='{}' resource='{}' handle={} state={} hasResource={} "
	    "remediation='bind a persistent resource through a registered frame-graph handle of the matching type with a native backing resource'",
	    resourceType,
	    operation,
	    name.empty() ? "<unnamed>" : name,
	    FormatResourceHandle(handle),
	    ResourceStateToString(state),
	    bHasResource);
	Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
}

void FrameGraph::BindPersistentResource(FrameGraphResourceHandle handle, PersistentResourceType type, RhiOwnedResourceHandle ownedResource, ResourceState currentState) noexcept
{
	if (!ownedResource)
	{
		FailPersistentBinding(handle, type, {}, currentState, false);
	}
	const RhiResourceHandle resource = m_renderHardwareInterface.GetResourceService().GetResourceHandle(ownedResource);
	BindPersistentResource(handle, type, resource, currentState);
}

void FrameGraph::BindPersistentResource(FrameGraphResourceHandle handle, PersistentResourceType type, RhiResourceHandle resource, ResourceState currentState) noexcept
{
	if (!handle.IsValid())
	{
		return;
	}
	if (!resource || !m_resourceRegistry.IsRegistered(handle))
	{
		FailPersistentBinding(handle, type, {}, currentState, static_cast<bool>(resource));
	}

	const FrameGraphResourceMetadata& metadata = m_resourceRegistry.GetMetadata(handle);
	bool bMatchingType = false;
	switch (type)
	{
		case PersistentResourceType::Buffer:
			bMatchingType = metadata.kind == FrameGraphResourceKind::Buffer;
			break;
		case PersistentResourceType::Texture:
			bMatchingType = IsFrameGraphTexture(metadata.kind);
			break;
		case PersistentResourceType::AccelerationStructure:
			bMatchingType = metadata.kind == FrameGraphResourceKind::AccelerationStructure;
			break;
	}
	if (!bMatchingType || metadata.ownership != FrameGraphResourceOwnership::ExternalPersistent)
	{
		FailPersistentBinding(handle, type, metadata.debugName, currentState, true);
	}

	if (type == PersistentResourceType::AccelerationStructure)
	{
		m_resourceResolver.SetResolvedAccess(handle, FrameGraphResourceAccess{.resource = resource});
	}
	else
	{
		FrameGraphResourceAccess& access = m_resourceResolver.GetResolvedAccess(handle);
		if (access.resource.Value != resource.Value)
		{
			ReleaseExternalResourceViews(handle);
			access.resource = resource;
		}
	}
	m_resourceRegistry.SetExternalContentsProduced(handle, true);
	m_resourceStateTracker.UpdateCurrentState(handle, currentState);
}

void FrameGraph::BindPersistentBuffer(FrameGraphBufferHandle handle, RhiResourceHandle resource, ResourceState currentState) noexcept
{
	BindPersistentResource(handle.GetResourceHandle(), PersistentResourceType::Buffer, resource, currentState);
}

void FrameGraph::BindPersistentTexture(FrameGraphTextureHandle handle, RhiOwnedResourceHandle resource, ResourceState currentState) noexcept
{
	BindPersistentResource(handle.GetResourceHandle(), PersistentResourceType::Texture, resource, currentState);
}

void FrameGraph::BindPersistentAccelerationStructure(FrameGraphAccelerationStructureHandle handle, RhiOwnedResourceHandle resource, ResourceState currentState) noexcept
{
	BindPersistentResource(handle.GetResourceHandle(), PersistentResourceType::AccelerationStructure, resource, currentState);
}

void FrameGraph::BindPersistentTexture(
    FrameGraphTextureHandle handle,
    RhiOwnedResourceHandle resource,
    RhiResourceViewHandle shaderResourceView,
    const FrameGraphTextureDesc& desc,
    ResourceState currentState) noexcept
{
	if (!handle.IsValid() || !resource || !shaderResourceView)
	{
		return;
	}

	const FrameGraphResourceHandle resourceHandle = handle.GetResourceHandle();
	if (!m_resourceRegistry.IsRegistered(resourceHandle))
	{
		return;
	}

	FrameGraphResourceMetadata& metadata = m_resourceRegistry.GetMetadata(resourceHandle);
	if (!IsFrameGraphTexture(metadata.kind) || metadata.ownership != FrameGraphResourceOwnership::ExternalPersistent)
	{
		return;
	}
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, metadata.debugName);
	if (metadata.textureDesc.width != resolvedDesc.width || metadata.textureDesc.height != resolvedDesc.height || metadata.textureDesc.format != resolvedDesc.format
	    || metadata.textureDesc.sampleCount != resolvedDesc.sampleCount)
	{
		ReleaseExternalResourceViews(resourceHandle);
	}
	metadata.textureDesc = resolvedDesc;
	BindPersistentTexture(handle, resource, currentState);
	FrameGraphResourceAccess& access = m_resourceResolver.GetResolvedAccess(resourceHandle);
	if (access.shaderResourceView != shaderResourceView)
	{
		if (access.shaderResourceView && access.bOwnsShaderResourceView)
		{
			m_renderHardwareInterface.GetDescriptorService().ReleaseResourceView(access.shaderResourceView);
		}
		access.shaderResourceView = shaderResourceView;
		access.bOwnsShaderResourceView = false;
	}
}

void FrameGraph::BindPersistentBuffer(FrameGraphBufferHandle handle, RhiOwnedResourceHandle resource, const FrameGraphBufferDesc& desc, ResourceState currentState) noexcept
{
	if (!handle.IsValid())
	{
		return;
	}

	FrameGraphResourceMetadata& metadata = m_resourceRegistry.GetMetadata(handle.GetResourceHandle());
	const std::string resourceName = metadata.bufferDesc.name;
	const FrameGraphBufferDesc resolvedDesc = ResolveBufferDesc(desc, resourceName);
	if (metadata.bufferDesc.sizeInBytes != resolvedDesc.sizeInBytes || metadata.bufferDesc.strideInBytes != resolvedDesc.strideInBytes)
	{
		ReleaseExternalResourceViews(handle.GetResourceHandle());
	}
	metadata.bufferDesc = resolvedDesc;
	BindPersistentResource(handle.GetResourceHandle(), PersistentResourceType::Buffer, resource, currentState);
}

FrameGraphResourceHandle FrameGraph::AllocateDynamicResourceHandle() noexcept
{
	const FrameGraphResourceHandle handle{m_nextDynamicResourceIndex};
	++m_nextDynamicResourceIndex;
	return handle;
}
