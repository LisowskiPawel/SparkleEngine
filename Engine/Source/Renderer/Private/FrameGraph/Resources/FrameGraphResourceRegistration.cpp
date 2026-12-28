// How a frame names the resources its passes use: created for this frame, or registered from an owner that outlives it.

#include "FrameGraph/FrameGraph.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Resources/OwnedStructuredBuffer.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <algorithm>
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

static bool MatchesExternalResource(const FrameGraphResource& existing, const FrameGraphResource& incoming)
{
	const bool bSameState = existing.Kind == incoming.Kind && existing.InitialState == incoming.InitialState;
	const bool bCompatible = bSameState && existing.Pooled == incoming.Pooled;
	if (!bCompatible)
	{
		return false;
	}

	const bool bBuffer = existing.Kind == FrameGraphResourceKind::Buffer;
	if (bBuffer)
	{
		const bool bSameLayout = existing.BufferDesc.SizeInBytes == incoming.BufferDesc.SizeInBytes && existing.BufferDesc.StrideInBytes == incoming.BufferDesc.StrideInBytes;
		return bSameLayout;
	}

	const bool bAccelerationStructure = existing.Kind == FrameGraphResourceKind::AccelerationStructure;
	if (bAccelerationStructure)
	{
		return true;
	}

	const auto& current = existing.TextureDesc;
	const auto& requested = incoming.TextureDesc;
	const bool bSameView = existing.Access.ShaderResourceView == incoming.Access.ShaderResourceView;
	const bool bSameLayout = current.Extent == requested.Extent && current.Format == requested.Format;
	const bool bSameAttachments = current.bDepthStencil == requested.bDepthStencil && current.ClearColor == requested.ClearColor;
	const bool bSameTexture = bSameView && bSameLayout;
	const bool bMatches = bSameTexture && bSameAttachments;
	return bMatches;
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

	// Culling and queue dependencies use the graph handle, even when two passes name the same allocation differently.
	const auto existing = std::ranges::find_if(
		m_resources,
		[nativeResource](const FrameGraphResource& entry)
		{
			const bool bSameResource = entry.bExternal && entry.Access.Resource.Value == nativeResource.Value;
			return bSameResource;
		});
	const bool bAlreadyRegistered = existing != m_resources.end();
	if (bAlreadyRegistered)
	{
		const bool bMatches = MatchesExternalResource(*existing, resource);
		if (!bMatches)
		{
			throw Diagnostics::Error(std::format("Conflicting frame graph imports '{}' and '{}' for the same GPU resource.", existing->DebugName, resource.DebugName));
		}

		const FrameGraphResourceHandle handle{static_cast<std::uint32_t>(existing - m_resources.begin())};
		return handle;
	}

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

FrameGraphBufferHandle FrameGraph::RegisterExternalBuffer(const StructuredBufferView& buffer, std::string_view name)
{
	const bool bHasStorage = buffer.Resource && buffer.SizeInBytes > 0;
	const bool bUploaded = bHasStorage && buffer.StrideInBytes > 0;
	if (!bUploaded)
	{
		const auto message = std::format("Structured buffer '{}' was not uploaded for this frame.", name);
		Diagnostics::Fatal(g_frameGraphResourceLogger, __FILE__, __LINE__, message);
	}

	const auto desc = FrameGraphBufferDesc::Create(name, buffer.SizeInBytes, buffer.StrideInBytes);
	const auto resourceHandle = m_dynamicRhi.GetResourceService().GetResourceHandle(buffer.Resource);
	auto registerExternalBuffer = RegisterExternalBuffer(desc, resourceHandle, RhiResourceState::ShaderResource);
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
