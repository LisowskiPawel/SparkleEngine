// What a rendered frame leaves behind for its viewport.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>

struct ViewportFrameProducts final
{
	std::uint64_t Generation = 0;
	RenderViewportExtent OutputExtent;
	FrameGraphTextureHandle FinalColorLdr;
};
