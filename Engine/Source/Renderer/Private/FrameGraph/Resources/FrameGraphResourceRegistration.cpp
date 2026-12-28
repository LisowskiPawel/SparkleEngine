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
	const bool bHasNativeResource = static_cast<bool>(nativeResource);
	if (!bHasNativeResource)
	{
		const auto stateName = ResourceStateToString(state);
		const auto message = std::format("Frame graph resource '{}' was registered in state {} without a native resource.", resource.DebugName, stateName);
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}
	resource.bExternal = true;
	resource.InitialState = state;
	resource.Access.Resource = nativeResource;
	auto registerExternalResource = RegisterResource(std::move(resource));
	return registerExternalResource;
}

FrameGraphTextureHandle FrameGraph::CreateTexture(const FrameGraphTextureDesc& desc)
{
	FrameGraphTextureHandle texture = {RegisterResource({.Kind = FrameGraphResourceKind::Texture, .DebugName = desc.Name, .TextureDesc = desc})};
	return texture;
}

FrameGraphBufferHandle FrameGraph::CreateBuffer(const FrameGraphBufferDesc& desc)
{
	FrameGraphBufferHandle buffer = {RegisterResource({.Kind = FrameGraphResourceKind::Buffer, .DebugName = desc.Name, .BufferDesc = desc})};
	return buffer;
}

FrameGraphTextureHandle FrameGraph::RegisterExternalTexture(const PooledResourceRef& texture, std::string_view name)
{
	assert(texture);
	const PooledResourceDesc& stored = texture->GetDesc();
	const FrameGraphTextureDesc desc{
		.Name = std::string(name),
		.Extent = {stored.Texture.Width, stored.Texture.Height},
		.Format = stored.Texture.Format,
		.ClearColor = stored.Texture.ClearValue.Color,
		.bDepthStencil = stored.Texture.bAllowDepthStencil};
	FrameGraphResource resource{.Kind = FrameGraphResourceKind::Texture, .DebugName = desc.Name, .TextureDesc = desc, .Pooled = texture.get(), .PoolReference = texture};
	const auto& textureResource = texture->GetResource();
	const auto state = texture->GetState();
	FrameGraphTextureHandle registerExternalTexture = {RegisterExternalResource(std::move(resource), textureResource, state)};
	return registerExternalTexture;
}

FrameGraphTextureHandle FrameGraph::RegisterExternalTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, RhiResourceState state)
{
	const bool bHasShaderResourceView = static_cast<bool>(shaderResourceView);
	if (!bHasShaderResourceView)
	{
		const auto message = std::format("Registered frame-graph texture '{}' has no shader resource view.", desc.Name);
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}
	FrameGraphResource texture{.Kind = FrameGraphResourceKind::Texture, .DebugName = desc.Name, .TextureDesc = desc, .Access = {.ShaderResourceView = shaderResourceView}};
	const RhiResourceHandle nativeResource = m_dynamicRhi.GetResourceService().GetResourceHandle(resource);
	FrameGraphTextureHandle registerExternalTexture = {RegisterExternalResource(std::move(texture), nativeResource, state)};
	return registerExternalTexture;
}

FrameGraphTextureHandle FrameGraph::RegisterBackBuffer(const FrameGraphTextureDesc& desc)
{
	const RhiResourceHandle backBuffer = m_dynamicRhi.GetPresentationService().GetBackBufferResource();
	FrameGraphTextureHandle registerBackBuffer = {
		RegisterExternalResource({.Kind = FrameGraphResourceKind::BackBuffer, .DebugName = desc.Name, .TextureDesc = desc}, backBuffer, RhiResourceState::Present)};
	return registerBackBuffer;
}

FrameGraphBufferHandle FrameGraph::RegisterExternalBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, RhiResourceState state)
{
	const auto resourceHandle = m_dynamicRhi.GetResourceService().GetResourceHandle(resource);
	auto registerExternalBuffer = RegisterExternalBuffer(desc, resourceHandle, state);
	return registerExternalBuffer;
}

FrameGraphBufferHandle FrameGraph::RegisterExternalBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, RhiResourceState state)
{
	FrameGraphBufferHandle registerExternalBuffer = {RegisterExternalResource({.Kind = FrameGraphResourceKind::Buffer, .DebugName = desc.Name, .BufferDesc = desc}, resource, state)};
	return registerExternalBuffer;
}

FrameGraphAccelerationStructureHandle FrameGraph::RegisterExternalAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource)
{
	const RhiResourceHandle nativeResource = m_dynamicRhi.GetResourceService().GetResourceHandle(resource);
	FrameGraphAccelerationStructureHandle registerExternalAccelerationStructure = {
		RegisterExternalResource({.Kind = FrameGraphResourceKind::AccelerationStructure, .DebugName = std::string(name)}, nativeResource, RhiResourceState::RayTracingAccelerationStructure)};
	return registerExternalAccelerationStructure;
}

void FrameGraph::QueueTextureExtraction(FrameGraphTextureHandle texture, PooledResourceRef* target)
{
	FrameGraphResource& resource = m_resources[texture.Index];
	assert(target != nullptr && resource.ExtractionTarget == nullptr);
	resource.ExtractionTarget = target;
}
