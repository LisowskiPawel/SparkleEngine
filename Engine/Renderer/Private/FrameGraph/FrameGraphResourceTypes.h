#pragma once

#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Interop/ResourceState.h"

#include <cstdint>
#include <string>

enum class FrameGraphResourceKind : std::uint8_t
{
	BackBuffer,
	DepthStencil,
	ColorRenderTarget,
	Buffer,
	AccelerationStructure
};

constexpr bool IsFrameGraphTexture(FrameGraphResourceKind kind) noexcept
{
	const bool bColor = kind == FrameGraphResourceKind::BackBuffer || kind == FrameGraphResourceKind::ColorRenderTarget;
	return bColor || kind == FrameGraphResourceKind::DepthStencil;
}

enum class FrameGraphResourceOwnership : std::uint8_t
{
	Transient,
	Imported,
	ExternalPersistent,
};

constexpr bool IsExternalFrameGraphResource(FrameGraphResourceOwnership ownership) noexcept
{
	return ownership == FrameGraphResourceOwnership::Imported || ownership == FrameGraphResourceOwnership::ExternalPersistent;
}

struct FrameGraphResourceMetadata
{
	FrameGraphResourceHandle handle = FrameGraphResourceHandle::Invalid();
	FrameGraphResourceKind kind = FrameGraphResourceKind::BackBuffer;
	FrameGraphResourceOwnership ownership = FrameGraphResourceOwnership::Transient;
	ResourceState initialState = ResourceState::Common;
	ResourceState finalState = ResourceState::Common;
	bool bHasExternalContents = false;
	std::string debugName;
	FrameGraphTextureDesc textureDesc{};
	FrameGraphBufferDesc bufferDesc{};
};
