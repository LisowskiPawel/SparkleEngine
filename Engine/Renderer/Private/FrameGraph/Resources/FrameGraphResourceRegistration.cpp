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

static FrameGraphTextureDesc ResolveTextureDesc(const FrameGraphTextureDesc& desc, const Window& window, std::string_view defaultName)
{
	const std::uint32_t width = desc.width > 0 ? desc.width : static_cast<std::uint32_t>(window.GetWidth());
	const std::uint32_t height = desc.height > 0 ? desc.height : static_cast<std::uint32_t>(window.GetHeight());
	const std::string debugName = desc.name.empty() ? std::string{defaultName} : desc.name;
	return FrameGraphTextureDesc{debugName, width, height, desc.format, desc.kind, desc.sampleCount, desc.clearColor};
}

static FrameGraphResourceKind ResolveTextureResourceKind(FrameGraphTextureKind kind) noexcept
{
	return kind == FrameGraphTextureKind::DepthStencil ? FrameGraphResourceKind::DepthStencil : FrameGraphResourceKind::ColorRenderTarget;
}

static FrameGraphBufferDesc ResolveBufferDesc(const FrameGraphBufferDesc& desc, std::string_view defaultName)
{
	FrameGraphBufferDesc resolvedDesc = desc;
	if (resolvedDesc.name.empty())
	{
		resolvedDesc.name = std::string(defaultName);
	}

	return resolvedDesc;
}

FrameGraphTextureHandle FrameGraph::ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, "BackBuffer");
	const FrameGraphResourceHandle handle = m_resourceRegistry.RegisterTexture(resolvedDesc, FrameGraphResourceKind::BackBuffer, FrameGraphResourceOwnership::Imported, initialState);
	return FrameGraphTextureHandle{handle};
}

FrameGraphTextureHandle FrameGraph::ReservePersistentTexture(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept
{
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, "PersistentTexture");
	const FrameGraphResourceHandle handle = m_resourceRegistry.RegisterTexture(resolvedDesc, ResolveTextureResourceKind(desc.kind), FrameGraphResourceOwnership::ExternalPersistent, initialState);
	return FrameGraphTextureHandle{handle};
}

FrameGraphTextureHandle FrameGraph::CreateTexture(const FrameGraphTextureDesc& desc) noexcept
{
	const FrameGraphTextureDesc resolvedDesc = ResolveTextureDesc(desc, m_window, "Texture");
	const FrameGraphResourceKind kind = ResolveTextureResourceKind(desc.kind);
	const FrameGraphResourceHandle handle = m_resourceRegistry.RegisterTexture(resolvedDesc, kind, FrameGraphResourceOwnership::Transient, ResourceState::Undefined);
	return FrameGraphTextureHandle{handle};
}

FrameGraphBufferHandle FrameGraph::CreateBuffer(const FrameGraphBufferDesc& desc) noexcept
{
	const FrameGraphBufferDesc resolvedDesc = ResolveBufferDesc(desc, "Buffer");
	const FrameGraphResourceHandle handle = m_resourceRegistry.RegisterBuffer(resolvedDesc, FrameGraphResourceOwnership::Transient, ResourceState::Common);
	return FrameGraphBufferHandle{handle};
}

void FrameGraph::BindImportedResource(const FrameGraphResourceRegistry::Entry& entry, RhiResourceHandle resource, ResourceState state) const noexcept
{
	const auto& metadata = entry.metadata;
	if (!resource || metadata.ownership != FrameGraphResourceOwnership::ExternalPersistent)
	{
		const auto message = std::format(
		    "Frame graph could not bind imported resource '{}' (handle {}, state {}, has native resource {}).",
		    metadata.debugName,
		    metadata.handle.index,
		    ResourceStateToString(state),
		    static_cast<bool>(resource));
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}

	if (entry.access.resource.Value != resource.Value)
	{
		entry.access.ReleaseViews(m_renderHardwareInterface.GetDescriptorService());
		entry.access.resource = resource;
	}
	entry.runtimeState = state;
}

FrameGraphAccelerationStructureHandle FrameGraph::ImportAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource) noexcept
{
	constexpr auto state = ResourceState::RayTracingAccelerationStructure;
	const auto handle = m_resourceRegistry.RegisterPersistentAccelerationStructure(name, state);
	const auto native = m_renderHardwareInterface.GetResourceService().GetResourceHandle(resource);
	BindImportedResource(m_resourceRegistry.GetResource(handle), native, state);
	return FrameGraphAccelerationStructureHandle{handle};
}

FrameGraphTextureHandle FrameGraph::ImportTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, ResourceState state) noexcept
{
	const FrameGraphTextureDesc resolved = ResolveTextureDesc(desc, m_window, "PersistentTexture");
	const FrameGraphResourceKind kind = ResolveTextureResourceKind(resolved.kind);
	const auto handle = m_resourceRegistry.RegisterTexture(resolved, kind, FrameGraphResourceOwnership::ExternalPersistent, state);
	if (!shaderResourceView)
	{
		const auto message = std::format("Imported frame-graph texture '{}' has no shader resource view.", resolved.name);
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}

	auto& entry = m_resourceRegistry.GetResource(handle);
	const auto& registered = entry.metadata.textureDesc;
	const bool bExtentChanged = registered.width != resolved.width || registered.height != resolved.height;
	const bool bFormatChanged = registered.format != resolved.format || registered.sampleCount != resolved.sampleCount;
	if (bExtentChanged || bFormatChanged)
	{
		ReleaseExternalResourceViews(handle);
		m_resourceRegistry.GetMetadata(handle).textureDesc = resolved;
	}
	const auto native = m_renderHardwareInterface.GetResourceService().GetResourceHandle(resource);
	BindImportedResource(entry, native, state);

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
	return FrameGraphTextureHandle{handle};
}

FrameGraphBufferHandle FrameGraph::ImportBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, ResourceState state) noexcept
{
	const auto native = m_renderHardwareInterface.GetResourceService().GetResourceHandle(resource);
	return ImportBuffer(desc, native, state);
}

FrameGraphBufferHandle FrameGraph::ImportBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, ResourceState state) noexcept
{
	const auto resolved = ResolveBufferDesc(desc, "PersistentBuffer");
	const auto handle = m_resourceRegistry.RegisterBuffer(resolved, FrameGraphResourceOwnership::ExternalPersistent, state);
	FrameGraphBufferDesc& registered = m_resourceRegistry.GetMetadata(handle).bufferDesc;
	if (registered.sizeInBytes != resolved.sizeInBytes || registered.strideInBytes != resolved.strideInBytes)
	{
		ReleaseExternalResourceViews(handle);
		registered.sizeInBytes = resolved.sizeInBytes;
		registered.strideInBytes = resolved.strideInBytes;
	}
	BindImportedResource(m_resourceRegistry.GetResource(handle), resource, state);
	return FrameGraphBufferHandle{handle};
}
