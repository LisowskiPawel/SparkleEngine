#pragma once

#include "FrameGraph/FrameGraphAttachment.h"

#include <array>
#include <cstdint>

struct FrameGraphRenderTargetBindings final
{
	std::array<FrameGraphAttachmentBinding, 8> Colors = {};
	std::uint32_t ColorCount = 0;
	FrameGraphAttachmentBinding DepthStencil = {};
	bool bHasDepthStencil = false;
};
