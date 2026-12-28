// How a frame names the resources its passes use: created for this frame, or registered from an owner that outlives it.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <cassert>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameGraphResourceLogger, "Renderer.FrameGraph");

FrameGraphResourceHandle FrameGraph::RegisterResource(FrameGraphResource resource)
{
	const FrameGraphResourceHandle handle{static_cast<std::uint32_t>(m_resources.size())};
	assert(handle.IsValid());
	m_resources.push_back(std::move(resource));
	return handle;
}

FrameGraphResourceHandle FrameGraph::RegisterExternalResource(FrameGraphResource resource, RhiResourceHandle nativeResource, RhiResourceState state)
{
	if (!nativeResource)
	{
		const auto message = std::format("Frame graph resource '{}' was registered in state {} without a native resource.", resource.debugName, ResourceStateToString(state));
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}
	resource.bExternal = true;
	resource.initialState = state;
	resource.access.resource = nativeResource;
	return RegisterResource(std::move(resource));
}

FrameGraphTextureHandle FrameGraph::CreateTexture(const FrameGraphTextureDesc& desc)
{
	return {RegisterResource({.kind = FrameGraphResourceKind::Texture, .debugName = desc.name, .textureDesc = desc})};
}

FrameGraphBufferHandle FrameGraph::CreateBuffer(const FrameGraphBufferDesc& desc)
{
	return {RegisterResource({.kind = FrameGraphResourceKind::Buffer, .debugName = desc.name, .bufferDesc = desc})};
}

FrameGraphTextureHandle FrameGraph::RegisterExternalTexture(const PooledResourceRef& texture, std::string_view name)
{
	assert(texture);
	const PooledResourceDesc& stored = texture->GetDesc();
	const FrameGraphTextureDesc desc{
		.name = std::string(name),
		.extent = {stored.Texture.Width, stored.Texture.Height},
		.format = stored.Texture.Format,
		.clearColor = stored.Texture.ClearValue.Color,
		.bDepthStencil = stored.Texture.bAllowDepthStencil};
	FrameGraphResource resource{.kind = FrameGraphResourceKind::Texture, .debugName = desc.name, .textureDesc = desc, .pooled = texture.get(), .poolReference = texture};
	return {RegisterExternalResource(std::move(resource), texture->GetResource(), texture->GetState())};
}

FrameGraphTextureHandle FrameGraph::RegisterExternalTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, RhiResourceState state)
{
	if (!shaderResourceView)
	{
		const auto message = std::format("Registered frame-graph texture '{}' has no shader resource view.", desc.name);
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}
	FrameGraphResource texture{.kind = FrameGraphResourceKind::Texture, .debugName = desc.name, .textureDesc = desc, .access = {.shaderResourceView = shaderResourceView}};
	const RhiResourceHandle nativeResource = m_dynamicRhi.GetResourceService().GetResourceHandle(resource);
	return {RegisterExternalResource(std::move(texture), nativeResource, state)};
}

FrameGraphTextureHandle FrameGraph::RegisterBackBuffer(const FrameGraphTextureDesc& desc)
{
	const RhiResourceHandle backBuffer = m_dynamicRhi.GetPresentationService().GetBackBufferResource();
	return {RegisterExternalResource({.kind = FrameGraphResourceKind::BackBuffer, .debugName = desc.name, .textureDesc = desc}, backBuffer, RhiResourceState::Present)};
}

FrameGraphBufferHandle FrameGraph::RegisterExternalBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, RhiResourceState state)
{
	return RegisterExternalBuffer(desc, m_dynamicRhi.GetResourceService().GetResourceHandle(resource), state);
}

FrameGraphBufferHandle FrameGraph::RegisterExternalBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, RhiResourceState state)
{
	return {RegisterExternalResource({.kind = FrameGraphResourceKind::Buffer, .debugName = desc.name, .bufferDesc = desc}, resource, state)};
}

FrameGraphAccelerationStructureHandle FrameGraph::RegisterExternalAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource)
{
	const RhiResourceHandle nativeResource = m_dynamicRhi.GetResourceService().GetResourceHandle(resource);
	return {RegisterExternalResource({.kind = FrameGraphResourceKind::AccelerationStructure, .debugName = std::string(name)}, nativeResource, RhiResourceState::RayTracingAccelerationStructure)};
}

void FrameGraph::QueueTextureExtraction(FrameGraphTextureHandle texture, PooledResourceRef* target)
{
	FrameGraphResource& resource = m_resources[texture.index];
	assert(target != nullptr && resource.extractionTarget == nullptr);
	resource.extractionTarget = target;
}
