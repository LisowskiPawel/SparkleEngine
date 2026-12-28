// The color and depth textures a raster pass draws into, and whether each is cleared first.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

#include <array>
#include <cstdint>

enum class FrameGraphAttachmentLoadAction : std::uint8_t
{
	Load = 0,
	Clear = 1,
};

struct FrameGraphAttachmentBinding final
{
	FrameGraphTextureHandle Handle = {};
	FrameGraphAttachmentLoadAction Load = FrameGraphAttachmentLoadAction::Load;
};

struct FrameGraphRenderTargetBindings final
{
	std::array<FrameGraphAttachmentBinding, 8> Colors = {};
	std::uint32_t ColorCount = 0;
	FrameGraphAttachmentBinding DepthStencil = {};
	bool bHasDepthStencil = false;
};
