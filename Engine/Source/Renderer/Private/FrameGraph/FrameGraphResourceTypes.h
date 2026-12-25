#pragma once

#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Resources/RhiResourceState.h"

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
	External,
};

struct FrameGraphResourceMetadata
{
	FrameGraphResourceHandle handle = {};
	FrameGraphResourceKind kind = FrameGraphResourceKind::BackBuffer;
	FrameGraphResourceOwnership ownership = FrameGraphResourceOwnership::Transient;
	RhiResourceState initialState = RhiResourceState::Common;
	RhiResourceState finalState = RhiResourceState::Common;
	std::string debugName;
	FrameGraphTextureDesc textureDesc{};
	FrameGraphBufferDesc bufferDesc{};
};
